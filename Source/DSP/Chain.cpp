#include "DSP/Chain.h"

namespace nv {
void ChainProcessor::prepare(const Geometry& g,Telemetry& t) {
    if(fft_.size()!=g.length) fft_.prepare(g.length);
    speech_.prepare(g);
    t.modelOk=speech_.valid();
}
void ChainProcessor::reset() noexcept {
    hum_.reset();
    clip_.reset();
    speech_.reset();
    denoiser_.reset();
    room_.reset();
    isolation_.reset();
    wind_.reset();
    breath_.reset();
    bleed_.reset();
    activity_.fill(0);
}
void ChainProcessor::toSpectrum(const Stereo& x,const Geometry& g,const Samples& w) noexcept {
    if(spectral_) return;
    for(int c=0;c<g.channels;++c) fft_.forward(x[c].data(),spectrum_[c].data(),w.data());
    spectral_=true;
}
void ChainProcessor::toTime(Stereo& x,const Geometry& g,const Samples& w,bool final) noexcept {
    for(int c=0;c<g.channels;++c) {
        if(spectral_) {
            if(final) fft_.inverse(spectrum_[c].data(),x[c].data());
            else {
                // A re-ordered time-domain repair can follow an STFT module.
                // Taper the inverse near zeros of the analysis window.
                fft_.inverse(spectrum_[c].data(),mono_.data());
                for(int i=0;i<g.length;++i) {
                    const float t=smoothStep(w[i]*20);
                    x[c][i]=mix(x[c][i],mono_[i]/std::max(w[i],.01f),t);
                }
            }
        } else if(final) {
            for(int i=0;i<g.length;++i) x[c][i]*=w[i];
        }
    }
    spectral_=false;
}

void ChainProcessor::analyseSpeech(const Geometry& g,const Samples& w,const History& past,Telemetry& t) noexcept {
    const float* src=past[0].data()+g.latency()-g.length;
    const float* right=past[1].data()+g.latency()-g.length;
    const bool dual=g.channels==2 && g.quality==Quality::Ultra;
    if(g.channels==2 && !dual) {
        float total=0,mid=0;
        for(int i=0;i<g.length;++i) {
            mono_[i]=(src[i]+right[i])*.5f;
            total+=src[i]*src[i]+right[i]*right[i];
            mid+=mono_[i]*mono_[i];
        }
        if(mid>.035f*total) src=mono_.data();
    }
    fft_.forward(src,guide_[0].data(),w.data());
    if(dual) fft_.forward(right,guide_[1].data(),w.data());
    t.neuralFrames.fetch_add(dual?2:1,std::memory_order_relaxed);
    if(!speech_.process(guide_[0],dual?&guide_[1]:nullptr,g)) {
        t.faults.fetch_add(1,std::memory_order_relaxed);
        t.modelOk=false;
    }
    t.voice.store(speech_.ready()?speech_.voice:0.f,std::memory_order_relaxed);
}

void ChainProcessor::render(Stereo& x,const Geometry& g,const Settings& s,Telemetry& t,
                            const Samples& window,const History& history) noexcept {
    spectral_=false;
    bands_.update(g,s);
    const bool show=t.monitor.enabled.load(std::memory_order_relaxed);
    std::array<float,6> original{},processed{};
    if(show) {
        toSpectrum(x,g,window);
        bands_.energy(spectrum_,g,original);
        spectral_=false;
    }
    const bool needNet=bands_.active && (s.mix(Denoise)>0 || s.mix(Isolation)>0);
    if(needNet) analyseSpeech(g,window,history,t);
    else { speech_.suspend(); t.voice.store(0,std::memory_order_relaxed); }
    if(!speech_.ready() || !s.mix(Denoise)) denoiser_.reset();
    if(!s.mix(DeHum)) hum_.reset();
    if(!s.mix(DeClip)) clip_.reset();
    if(!bands_.active || !s.mix(DeReverb)) room_.reset();
    if(!speech_.ready() || !s.mix(Isolation)) isolation_.reset();
    if(!bands_.active || !s.mix(DeWind)) wind_.reset();
    if(!bands_.active || !s.mix(DeBreath)) breath_.reset();
    if(!bands_.active || !s.mix(DeBleed)) bleed_.reset();
    if(bands_.active && (s.mix(Isolation)>0 || s.mix(DeWind)>0 || s.mix(DeBreath)>0 || s.mix(DeBleed)>0))
        pitch_.detect(history[0].data(),g);
    if(bands_.active && s.mix(DeBleed)>0)
        fft_.forward(history[2].data(),guide_[0].data(),window.data());
    Settings full=s;
    for(auto m:s.order()) {
        // A freshly woken neural stream has no aligned estimate yet.
        // Leave those frames untouched instead of applying an empty filter.
        const bool waiting=(m==Denoise || m==Isolation) && !speech_.ready();
        if(waiting || !s.mix(m) || (m>=DeWind && !bands_.active)) {
            activity_[m]=0;
            t.activity[m].store(0,std::memory_order_relaxed);
            continue;
        }
        const bool domainTime=m==DeHum || m==DeClip || m==DeClick;
        if(domainTime) toTime(x,g,window,false);
        else toSpectrum(x,g,window);
        const float wet=s.get(m,Wet)*.01f;
        full.set(m,Wet,100);
        if(show || wet<1) for(int c=0;c<g.channels;++c) {
            if(domainTime) std::copy_n(x[c].data(),g.length,beforeTime_[c].data());
            else std::copy_n(spectrum_[c].data(),g.bins(),beforeSpec_[c].data());
        }
        switch(m) {
            case DeClip: clip_.process(x,g,full); break;
            case DeClick: click_.process(x,g,full); break;
            case DeHum: hum_.process(x,g,full); break;
            case Denoise: denoiser_.apply(spectrum_,g,full,bands_,speech_); break;
            case DeReverb: room_.process(spectrum_,g,full,bands_); break;
            case Isolation: isolation_.process(spectrum_,g,full,bands_,speech_,pitch_); break;
            case DeWind: wind_.process(spectrum_,g,full,bands_,pitch_); break;
            case DeBreath: breath_.process(spectrum_,g,full,bands_,pitch_); break;
            case DeBleed: bleed_.process(spectrum_,guide_[0],g,full,bands_,pitch_); break;
            case moduleCount: break;
        }
        // A module's wet amount blends its complete result. Changing the
        // coefficients of a cascade is not equivalent to a parallel mix.
        if(wet<1) for(int c=0;c<g.channels;++c) {
            if(domainTime) {
                for(int i=0;i<g.length;++i) x[c][i]=mix(beforeTime_[c][i],x[c][i],wet);
            } else {
                for(int i=0;i<g.bins();++i) {
                    auto dry=beforeSpec_[c][i];
                    spectrum_[c][i]=dry+(spectrum_[c][i]-dry)*wet;
                }
            }
        }
        if(show) {
            float power=1.e-12f,removed=0;
            for(int c=0;c<g.channels;++c) {
                if(domainTime) for(int i=0;i<g.length;++i) {
                    const float old=beforeTime_[c][i],d=old-x[c][i];
                    power+=old*old;
                    removed+=d*d;
                } else for(int i=0;i<g.bins();++i) {
                    power+=std::norm(beforeSpec_[c][i]);
                    removed+=std::norm(beforeSpec_[c][i]-spectrum_[c][i]);
                }
            }
            const float distance=bound(std::sqrt(removed/power));
            activity_[m]=follow(activity_[m],distance,distance>activity_[m]?10.f:160.f,g.hopMs());
            t.activity[m].store(activity_[m],std::memory_order_relaxed);
        }
    }
    t.humHz.store(hum_.frequency(),std::memory_order_relaxed);
    if(show || bands_.solo) {
        const bool timeOnly=!spectral_ && !bands_.solo;
        toSpectrum(x,g,window);
        if(timeOnly) spectral_=false;
        if(show) {
            bands_.energy(spectrum_,g,processed);
            for(int i=0;i<6;++i) {
                float d=10*std::log10((original[i]+1.e-13f)/(processed[i]+1.e-13f));
                t.reduction[i].store(std::clamp(d,-36.f,90.f),std::memory_order_relaxed);
            }
        }
        if(bands_.solo) for(int c=0;c<g.channels;++c)
            for(int i=0;i<g.bins();++i) spectrum_[c][i]*=bands_.listen[i];
    }
    toTime(x,g,window,true);
}
} // namespace nv
