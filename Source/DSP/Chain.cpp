#include "DSP/Chain.h"

namespace nv {
void ChainProcessor::prepare(const Geometry& g,Telemetry& t) {
    if(fft_.size()!=g.length) fft_.prepare(g.length);
    speech_.prepare(g);
    t.modelOk=speech_.valid();
}
void ChainProcessor::reset() noexcept {
    hum_.reset();
    speech_.reset();
    denoiser_.reset();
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
    if(!speech_.process(guide_[0],dual?&guide_[1]:nullptr,g)) {
        t.faults.fetch_add(1,std::memory_order_relaxed);
        t.modelOk=false;
    }
    t.voice.store(speech_.voice,std::memory_order_relaxed);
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
    const bool needNet=s.mix(Denoise)>0 || s.mix(Isolation)>0;
    if(needNet) analyseSpeech(g,window,history,t);
    else { speech_.suspend(); t.voice.store(0,std::memory_order_relaxed); }
    if(!s.mix(Denoise)) denoiser_.reset();
    if(!s.mix(DeHum)) hum_.reset();
    for(auto m:s.order()) {
        if(!s.mix(m)) { t.activity[m].store(0,std::memory_order_relaxed); continue; }
        if(m==DeHum) {
            toTime(x,g,window,false);
            hum_.process(x,g,s);
        }
        if(m==Denoise) {
            toSpectrum(x,g,window);
            denoiser_.apply(spectrum_,g,s,bands_,speech_);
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
