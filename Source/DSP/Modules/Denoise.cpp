#include "DSP/Modules/Denoise.h"

namespace nv {
void Denoiser::apply(Spectra& x,const Geometry& g,const Settings& s,const Bands& bands,
                     const Speech& net) noexcept {
    const float strength=s.mix(Denoise);
    const float sensitivity=s.get(Denoise,Sensitivity)*.01f;
    const float preserve=s.get(Denoise,Preserve)*.01f;
    const float smooth=s.get(Denoise,Smooth)*.01f;
    const float threshold=gain(s.get(Denoise,Threshold))*g.length;
    const float release=std::exp(-g.hopMs()/(1+smooth*smooth*130));
    const float attack=std::exp(-g.hopMs()/(1+smooth*smooth*18));
    for(int i=0;i<g.bins();++i) {
        const Complex estimate=net.gains[i];
        const float amp=std::abs(estimate);
        const float power=std::norm(x[0][i])+(g.channels==2?std::norm(x[1][i]):0.f);
        const float quiet=threshold*threshold/(threshold*threshold+power+1e-14f);
        const float protect=preserve*(.12f+.5f*net.voice)*bound(amp*1.35f);
        float mask=amp+(1-std::min(amp,1.f))*(.5f-sensitivity)*.62f;
        mask=std::clamp(mask*(1-.23f*quiet),0.f,g.quality==Quality::Ultra?2.f:1.05f);
        // Rapidly reopen on consonants. Smooth the envelope without averaging
        // complex phases between unrelated frames.
        if(first_) prior_[i]=mask;
        mask=mix(mask,prior_[i],mask>prior_[i]?attack:release);
        prior_[i]=mask;
        const float phaseAmount=g.deep() ? (1-protect)*bound(amp*5) : 0;
        Complex desired=Complex(mask,0);
        if(phaseAmount>0) desired+=(estimate*(mask/(amp+1.e-12f))-desired)*phaseAmount;
        const float amt=strength*bands.reduction[i]*(1-protect);
        const Complex scale=Complex(1-amt,0)+amt*desired;
        for(int ch=0;ch<g.channels;++ch) x[ch][i]*=scale;
    }
    first_=false;
}
} // namespace nv
