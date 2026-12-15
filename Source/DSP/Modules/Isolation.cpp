#include "DSP/Modules/Isolation.h"
#include <numbers>

namespace nv {
void Pitch::detect(const float* x,const Geometry& g) noexcept {
    // Lag-normalised autocorrelation of a decimated, DC-corrected guide.
    // The decimation is used only for the pitch prior, never the sound.
    float samples[512]{};
    const int step=std::max({1,int(g.rate/11025),(g.length+511)/512});
    const int n=g.length/step;
    const float fs=g.rate/step;
    hz=confidence=0;
    if(n<20) return;
    float mean=0;
    for(int i=0;i<n;++i) {
        float sum=0;
        for(int j=0;j<step;++j) sum+=x[i*step+j];
        samples[i]=sum/step;
        mean+=samples[i];
    }
    for(int i=0;i<n;++i) samples[i]-=mean/n;
    const int start=std::max(2,int(fs/610.f));
    const int end=std::min(int(fs/72.f),n*2/3);
    float best=0;
    for(int lag=start;lag<=end;++lag) {
        float corr=0,norm=1e-10f;
        for(int i=lag;i<n;++i) {
            float a=samples[i],b=samples[i-lag];
            corr+=a*b;
            norm+=a*a+b*b;
        }
        float score=2*corr/norm-.095f*lag/n;
        if(score>best) { best=score; hz=fs/lag; }
    }
    confidence=smoothStep((best-.27f)/.58f);
}
float Pitch::harmonic(float f,float bin) const noexcept {
    if(!confidence || f<.65f*hz || f>7400) return 0;
    float distance=std::abs(f-std::round(f/hz)*hz);
    const float width=std::max(.9f*bin,.015f*f);
    return confidence*bound(1-distance/(width*1.65f))*bound((7600-f)/4200);
}
Isolator::Projection Isolator::direction(const Spectra& x,const Geometry& g,const Speech& net,
                                              const Pitch& pitch) noexcept {
    // Accumulate evidence per spatial direction. A single covariance
    // averages simultaneous sources, shifting the apparent voice position.
    const float decay=std::exp(-g.hopMs()/220.f);
    for(auto& bin:direct_) {
        bin.diagonal*=decay; bin.cross*=decay; bin.energy*=decay;
    }
    Vote frame{};
    constexpr float radiansToSector=sectors/(2*std::numbers::pi_v<float>);
    for(int k=0;k<g.bins();++k) {
        const float l=std::norm(x[0][k]),r=std::norm(x[1][k]);
        const float p=l+r;
        if(p<1.e-14f) continue;
        const float d=l-r,e=2*(x[0][k]*std::conj(x[1][k])).real();
        frame.diagonal+=d;
        frame.cross+=e;
        frame.energy+=p;
        if(!k || k*g.binHz()>=6200) continue;
        // A sustained note may have a very weak speech posterior. Add
        // harmonic evidence where both channels agree in amplitude
        // and phase up to a polarity reversal. Keep the two signs
        // distinct in the angular histogram below.
        const float aligned=smoothStep((std::abs(e)/p-.75f)*4.f);
        const float harmonic=pitch.harmonic(k*g.binHz(),g.binHz());
        const float prior=.44f*harmonic*(1-net.voice)*aligned;
        const float likely=bound(std::max(std::abs(net.gains[k]),prior));
        if(likely<.18f) continue;
        const float coherence=bound((d*d+e*e)/(p*p));
        if(coherence<.42f) continue;
        const float weight=likely*likely*likely*likely*coherence*coherence/std::sqrt(p);
        const int angle=int(std::lround(radiansToSector*std::atan2(e,d)));
        auto& bin=direct_[(angle+sectors)%sectors];
        bin.diagonal+=weight*d;
        bin.cross+=weight*e;
        bin.energy+=weight*p;
    }
    // A single, fully coherent source can move faster than the history.
    // In that case do not pan anything into a silent (or inverted) side.
    const float span=std::hypot(frame.diagonal,frame.cross);
    if(frame.energy>1.e-12f && span>.99998f*frame.energy)
        return {bound(.5f+.5f*frame.diagonal/span),.5f*frame.cross/span,1};
    Vote target{};
    float best=0,total=0;
    for(int i=0;i<sectors;++i) {
        const auto& a=direct_[(i+sectors-1)%sectors];
        const auto& b=direct_[i];
        const auto& c=direct_[(i+1)%sectors];
        total+=b.energy;
        const float score=(b.energy+.65f*(a.energy+c.energy))*(i==sectors/4?1.32f:1.f);
        if(score>best) {
            best=score;
            target={a.diagonal+b.diagonal+c.diagonal,a.cross+b.cross+c.cross,a.energy+b.energy+c.energy};
        }
    }
    const float spread=std::hypot(target.diagonal,target.cross);
    if(spread<1.e-12f || total<1.e-12f) return {};
    return {bound(.5f+.5f*target.diagonal/spread),.5f*target.cross/spread,
            smoothStep((target.energy/total-.11f)/.4f)};
}
void Isolator::process(Spectra& x,const Geometry& g,const Settings& s,const Bands& bands,
                       const Speech& net,const Pitch& pitch) noexcept {
    const float sensitivity=s.get(Isolation,Sensitivity)*.01f;
    const float preserve=s.get(Isolation,Preserve)*.01f;
    const float amount=s.mix(Isolation);
    const Envelope smooth(g.hopMs(),3.f,23.f);
    const bool stereo=g.channels==2;
    const auto axis=stereo?direction(x,g,net,pitch):Projection{};
    auto project=[&](Complex l,Complex r) {
        return std::array<Complex,2>{l*axis.left+r*axis.cross,r*(1-axis.left)+l*axis.cross};
    };
    for(int i=0;i<g.bins();++i) {
        const float freq=i*g.binHz();
        const float mask=bound(std::abs(net.gains[i]));
        const float harmonic=pitch.harmonic(freq,g.binHz());
        float focus=1.f;
        if(stereo) {
            const auto v=project(x[0][i],x[1][i]);
            const float p=std::norm(x[0][i])+std::norm(x[1][i]);
            focus=mix(1.f,bound((std::norm(v[0])+std::norm(v[1]))/(p+1.e-18f)),axis.strength);
        }
        // A speech prior is combined with spatial evidence and harmonic
        // support. A musical note can match both, so do not identify speakers.
        const float range=smoothStep((freq-42)/120)*(.52f+.48f*bound((10500-freq)/5500));
        float posterior=mask*(.83f+.17f*net.voice)+harmonic*(.14f+preserve*.42f);
        posterior+=(sensitivity-.5f)*.38f;
        float keep=smoothStep((posterior-.01f)/.89f)*(.62f+.38f*focus);
        keep+=preserve*(1-keep)*(.055f+.32f*range*(harmonic+.4f*net.voice));
        target_[i]=std::clamp(keep,.025f,1.f);
    }
    for(int i=0;i<g.bins();++i) {
        float w=target_[i]*.68f+.16f*(target_[std::max(0,i-1)]+target_[std::min(g.bins()-1,i+1)]);
        if(!first_) w=smooth(prior_[i],w);
        prior_[i]=w;
        const float a=amount*bands.reduction[i];
        const float mainGain=mix(1,w,a);
        if(!stereo) { x[0][i]*=mainGain; continue; }
        const float otherGain=mainGain-a*w*(.985f-.525f*preserve)*axis.strength;
        const auto v=project(x[0][i],x[1][i]);
        for(int ch=0;ch<2;++ch)
            x[ch][i]=x[ch][i]*otherGain+v[ch]*(mainGain-otherGain);
    }
    first_=false;
}
} // namespace nv
