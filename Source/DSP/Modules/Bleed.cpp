#include "DSP/Modules/Bleed.h"

namespace nv {
void Bleed::reset() noexcept {
    if(first_) return;
    first_=true;
    referenceFrames_=0;
    forgetReference();
    previous_.fill(0);
    background_.fill(0);
    prior_.fill(1);
}
void Bleed::forgetReference() noexcept {
    for(auto& mic:cross_) for(auto& c:mic) c.fill({});
    for(auto& p:power_) p.fill(0);
    for(auto& p:refPower_) p.fill(0);
    refCross_.fill({});
}
void Bleed::process(Spectra& x,const Spectra& ref,const Geometry& g,const Settings& s,
                    const Bands& bands,const Pitch& pitch,const Speech& net) noexcept {
    float refEnergy=0,energy=0,flux=0;
    for(int k=0;k<g.bins();++k) {
        const float p=std::norm(x[0][k])+(g.channels==2?std::norm(x[1][k]):0.f);
        refEnergy+=std::norm(ref[0][k])+std::norm(ref[1][k]);
        energy+=p;
        flux+=std::max(0.f,p-previous_[k]);
        previous_[k]=p;
    }
    const bool reference=refEnergy>1.e-12f*g.length*g.length;
    if(reference) referenceFrames_=std::min(100,referenceFrames_+1);
    else if(referenceFrames_>0 && --referenceFrames_==0) forgetReference();
    const float fluxRatio=flux/(energy+1.e-12f);
    const float sensitivity=s.get(DeBleed,Sensitivity)*.01f;
    const float preserve=s.get(DeBleed,Preserve)*.01f;
    const float amount=s.mix(DeBleed);
    const bool guided=g.deep() && !referenceFrames_ && net.ready();
    // Reduce repeated suppression when another stage has the same guide.
    const float shared=std::max(s.mix(Denoise),s.mix(Isolation));
    const Envelope bed(g.hopMs(),360.f,145.f),smooth(g.hopMs(),13.f,5.f);
    const float adaptation=1-std::exp(-g.hopMs()/(180.f-95*sensitivity));
    const float eps=std::max(1.e-11f,energy*1.e-9f);
    const float refFloor=std::max(1.e-11f,refEnergy*1.e-8f);
    for(int k=0;k<g.bins();++k) {
        const float freq=k*g.binHz(),p=previous_[k];
        const float harmonic=pitch.harmonic(freq,g.binHz());
        const float vocalProtect=bound(preserve*(harmonic+.33f*pitch.confidence));
        background_[k]=first_?p:bed(background_[k],p);
        const float steady=bound(background_[k]/(p+eps));
        const float transient=smoothStep((fluxRatio-.32f)*1.62f)*bound(1-2*steady);
        const float bass=1-smoothStep((freq-65)/130);
        const float offCentre=g.channels==2?bound(.5f*std::norm(x[0][k]-x[1][k])/(p+eps)):0;
        float bleed=bound(.31f*steady+.72f*transient+.5f*bass+.7f*offCentre);
        bleed*=1-vocalProtect;
        if(guided) {
            // A harmonic instrument can have a strong pitch prior even
            // when the network finds little evidence of a vocal. Weigh
            // that evidence together with persistence and onset cues.
            const float nonVocal=1-smoothStep((std::abs(net.gains[k])-.06f)/.8f);
            const float instrument=bound(.53f+.38f*steady+.31f*transient+.18f*bass+.28f*offCentre);
            const float candidate=nonVocal*instrument*(1-.39f*vocalProtect);
            bleed=mix(bleed,candidate,.78f-.41f*shared);
        }
        const float keep=1-bound(bleed*(.46f+.66f*sensitivity));
        prior_[k]=first_?keep:smooth(prior_[k],keep);

        if(!referenceFrames_) {
            const float scale=1-amount*bands.reduction[k]*(1-prior_[k]);
            for(int ch=0;ch<g.channels;++ch) x[ch][k]*=scale;
            continue;
        }
        // A two-input least-squares estimate per microphone and bin.
        // Ridge loading also handles a mono bus, two identical channels
        // or a polarity-inverted copy without dividing by a zero determinant.
        const auto l=ref[0][k],r=ref[1][k];
        float& ll=refPower_[0][k];
        float& rr=refPower_[1][k];
        auto& lr=refCross_[k];
        ll+=adaptation*(std::norm(l)-ll);
        rr+=adaptation*(std::norm(r)-rr);
        lr+=adaptation*(l*std::conj(r)-lr);
        const float ridge=refFloor+.004f*(ll+rr);
        const float a=ll+ridge,b=rr+ridge;
        const float inv=1.f/std::max(ridge*ridge,a*b-std::norm(lr));
        for(int ch=0;ch<g.channels;++ch) {
            auto& v=x[ch][k];
            auto& vl=cross_[ch][0][k];
            auto& vr=cross_[ch][1][k];
            auto& power=power_[ch][k];
            vl+=adaptation*(v*std::conj(l)-vl);
            vr+=adaptation*(v*std::conj(r)-vr);
            power+=adaptation*(std::norm(v)-power);
            Complex removed=v*(1-prior_[k]);
            if(reference) {
                const Complex hl=(b*vl-std::conj(lr)*vr)*inv;
                const Complex hr=(a*vr-lr*vl)*inv;
                const float coherent=(hl*std::conj(vl)+hr*std::conj(vr)).real();
                const float coherence=bound(coherent/(power+eps));
                const float trust=smoothStep((coherence-.03f)/(.58f-.38f*sensitivity))
                                   *bound(referenceFrames_/6.f);
                auto estimate=hl*l+hr*r;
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
