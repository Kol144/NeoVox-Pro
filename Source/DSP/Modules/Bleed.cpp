#include "DSP/Modules/Bleed.h"

namespace nv {
void Bleed::reset() noexcept {
    if(first_) return;
    first_=true;
    referenceFrames_=0;
    for(auto& c:cross_) c.fill({});
    for(auto& p:power_) p.fill(0);
    refPower_.fill(0);
    previous_.fill(0);
    background_.fill(0);
    prior_.fill(1);
}
void Bleed::process(Spectra& x,const Spectrum& ref,const Geometry& g,const Settings& s,
                    const Bands& bands,const Pitch& pitch) noexcept {
    float refEnergy=0,energy=0,flux=0;
    for(int k=0;k<g.bins();++k) {
        const float p=std::norm(x[0][k])+(g.channels==2?std::norm(x[1][k]):0.f);
        refEnergy+=std::norm(ref[k]);
        energy+=p;
        flux+=std::max(0.f,p-previous_[k]);
        previous_[k]=p;
    }
    const bool reference=refEnergy>1.e-12f*g.length*g.length;
    if(reference) referenceFrames_=std::min(100,referenceFrames_+1);
    else referenceFrames_=std::max(0,referenceFrames_-1);
    const float fluxRatio=flux/(energy+1.e-12f);
    const float sensitivity=s.get(DeBleed,Sensitivity)*.01f;
    const float preserve=s.get(DeBleed,Preserve)*.01f;
    const float amount=s.mix(DeBleed);
    const float adaptation=1-std::exp(-g.hopMs()/(180.f-95*sensitivity));
    const float eps=std::max(1.e-11f,energy*1.e-9f);
    const float refFloor=std::max(1.e-11f,refEnergy*1.e-8f);
    for(int k=0;k<g.bins();++k) {
        const float freq=k*g.binHz(),p=previous_[k],rp=std::norm(ref[k]);
        const float harmonic=pitch.harmonic(freq,g.binHz());
        const float vocalProtect=bound(preserve*(harmonic+.33f*pitch.confidence));
        background_[k]=first_?p:follow(background_[k],p,p>background_[k]?360.f:145.f,g.hopMs());
        const float steady=bound(background_[k]/(p+eps));
        const float transient=smoothStep((fluxRatio-.32f)*1.62f)*bound(1-2*steady);
        const float bass=1-smoothStep((freq-65)/130);
        const float offCentre=g.channels==2?bound(.5f*std::norm(x[0][k]-x[1][k])/(p+eps)):0;
        float bleed=bound(.31f*steady+.72f*transient+.5f*bass+.7f*offCentre);
        bleed*=1-vocalProtect;
        const float keep=1-bound(bleed*(.46f+.66f*sensitivity));
        prior_[k]=first_?keep:follow(prior_[k],keep,keep>prior_[k]?13.f:5.f,g.hopMs());

        // Per-bin exponentially weighted least squares. Only the component
        // coherent with the reference is subtracted; no sidechain is required.
        refPower_[k]+=adaptation*(rp-refPower_[k]);
        for(int ch=0;ch<g.channels;++ch) {
            auto& v=x[ch][k];
            auto& cross=cross_[ch][k];
            auto& power=power_[ch][k];
            cross+=adaptation*(v*std::conj(ref[k])-cross);
            power+=adaptation*(std::norm(v)-power);
            Complex removed=v*(1-prior_[k]);
            if(reference) {
                const float coherence=bound(std::norm(cross)/((power+eps)*(refPower_[k]+refFloor)));
                const float trust=smoothStep((coherence-.03f)/(.58f-.38f*sensitivity))
                                   *bound(referenceFrames_/6.f);
                auto estimate=cross*ref[k]/(refPower_[k]+refFloor);
                const float cap=1.4f*std::abs(v);
                if(std::abs(estimate)>cap) estimate*=cap/(std::abs(estimate)+1.e-14f);
                removed=estimate*(trust*(1-.35f*vocalProtect))+.08f*removed*(1-trust);
            }
            v-=amount*bands.reduction[k]*removed;
        }
    }
    first_=false;
}
} // namespace nv
