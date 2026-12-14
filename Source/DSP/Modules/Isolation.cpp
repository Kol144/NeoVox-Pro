#include "DSP/Modules/Isolation.h"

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
void Isolator::process(Spectra& x,const Geometry& g,const Settings& s,const Bands& bands,
                       const Speech& net,const Pitch& pitch) noexcept {
    const float sensitivity=s.get(Isolation,Sensitivity)*.01f;
    const float preserve=s.get(Isolation,Preserve)*.01f;
    const float amount=s.mix(Isolation);
    const Envelope smooth(g.hopMs(),3.f,23.f);
    const bool stereo=g.channels==2;
    for(int i=0;i<g.bins();++i) {
        const float freq=i*g.binHz();
        const float mask=bound(std::abs(net.gains[i]));
        const float harmonic=pitch.harmonic(freq,g.binHz());
        float focus=1.f;
        if(stereo) {
            float mid=std::norm(x[0][i]+x[1][i]),side=std::norm(x[0][i]-x[1][i]);
            focus=(mid+1e-12f)/(mid+side+1e-12f);
        }
        // A speech prior is combined with centre likelihood and harmonic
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
        const float midGain=mix(1,w,a);
        if(!stereo) { x[0][i]*=midGain; continue; }
        const float sideGain=mix(1,w*(.09f+.45f*preserve),a);
        const auto mid=(x[0][i]+x[1][i])*(.5f*midGain);
        const auto side=(x[0][i]-x[1][i])*(.5f*sideGain);
        x[0][i]=mid+side;
        x[1][i]=mid-side;
    }
    first_=false;
}
} // namespace nv
