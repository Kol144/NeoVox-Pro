#include "DSP/Modules/Room.h"

namespace nv {
void Room::reset() noexcept {
    if(!frames_) return;
    cursor_=frames_=0;
    for(auto& coeff:weights_) coeff.fill({});
    late_.fill(0); peak_.fill(0); gain_.fill(1);
}
void Room::process(Spectra& x,const Geometry& g,const Settings& s,const Bands& bands) noexcept {
    const auto quality=g.quality;
    const int taps=quality==Quality::Ultra?maxTaps:(quality==Quality::Balanced?7:3);
    const int delay=std::clamp(int(std::lround(28.f/g.hopMs())),2,7);
    const int used=std::clamp(frames_-delay+1,0,taps);
    const float sense=s.get(DeReverb,Sensitivity)*.01f;
    const float protect=s.get(DeReverb,Preserve)*.01f;
    const float decay=std::exp(-13.81551f*g.hopMs()/s.get(DeReverb,Release));
    const float amount=s.mix(DeReverb);
    const Envelope smooth(g.hopMs(),2.f,14.f);
    const float mu=.08f+.18f*sense;
    const float loss=1.f-.0018f*g.hopMs()/10.f;
    const float eps=1.e-11f*g.length;
    std::array<const Spectra*,maxTaps> lag{};
    for(int j=0;j<used;++j) lag[j]=&past_[(cursor_+historyLength-delay-j)%historyLength];
    if(!frames_) gain_.fill(1);
    for(int c=0;c<g.channels;++c)
        std::copy_n(x[c].data(),g.bins(),past_[cursor_][c].data());

    for(int f=0;f<g.bins();++f) {
        float power=0,delayed=0,normal=eps;
        Complex pred[2]{},error[2]{};
        for(int ch=0;ch<g.channels;++ch) {
            power+=std::norm(x[ch][f]);
            if(used) delayed+=std::norm((*lag[0])[ch][f]);
            for(int j=0;j<used;++j) {
                const auto p=(*lag[j])[ch][f];
                normal+=std::norm(p);
                pred[ch]+=weights_[j][f]*p;
            }
            error[ch]=x[ch][f]-pred[ch];
        }
        // Recent direct energy regularises the update. A new onset cannot
        // immediately train the filter to cancel the direct syllable.
        late_[f]=decay*late_[f]+(1-decay)*delayed;
        peak_[f]=std::max(delayed,decay*peak_[f]);
        const float scale=mu/(normal+(1+protect*4)*power+.12f*late_[f]);
        for(int j=0;j<used;++j) {
            Complex cross{};
            for(int ch=0;ch<g.channels;++ch)
                cross+=error[ch]*std::conj((*lag[j])[ch][f]);
            Complex& coeff=weights_[j][f];
            coeff=coeff*loss+cross*scale;
            if(std::norm(coeff)>.16f) coeff*=.4f/std::abs(coeff);
        }
        const float tail=.68f*late_[f]+.32f*peak_[f];
        const float relative=tail/(power+tail+eps);
        const float falling=smoothStep((relative-.27f-.16f*protect)*1.8f);
        const float attenuation=(.32f+2.7f*sense)*falling;
        newGain_[f]=1/std::sqrt(1+attenuation*tail/(power+.055f*tail+eps));
        float estimated=std::norm(pred[0])+std::norm(pred[1]);
        const float limit=std::min(1.f,.62f*std::sqrt(power/(estimated+eps)));
        const float projection=std::max(0.f,(pred[0]*std::conj(x[0][f])).real()
              +(g.channels==2?(pred[1]*std::conj(x[1][f])).real():0.f));
        const float trust=bound(projection*2/(estimated+power+eps));
        const float factor=(1-.74f*protect)*(.15f+.68f*falling)*trust*limit;
        for(int ch=0;ch<g.channels;++ch) predicted_[ch][f]=pred[ch]*factor;
    }
    for(int f=0;f<g.bins();++f) {
        const float avg=.65f*newGain_[f]+.175f*(newGain_[std::max(0,f-1)]+newGain_[std::min(g.bins()-1,f+1)]);
        const float keep=gain_[f]=smooth(gain_[f],avg);
        const float blend=amount*bands.reduction[f];
        for(int c=0;c<g.channels;++c) {
            const Complex before=x[c][f];
            x[c][f]+=blend*((before-predicted_[c][f])*keep-before);
        }
    }
    cursor_=(cursor_+1)%historyLength;
    frames_=std::min(frames_+1,historyLength);
}
} // namespace nv
