#include "DSP/Modules/Air.h"

namespace nv {
namespace {
float energy(const Spectra& x,int bin,int channels) noexcept {
    return channels==2 ? .5f*(std::norm(x[0][bin])+std::norm(x[1][bin])) : std::norm(x[0][bin]);
}
}
void Wind::process(Spectra& x,const Geometry& g,const Settings& s,const Bands& bands,
                   const Pitch& pitch) noexcept {
    const float sense=s.get(DeWind,Sensitivity)*.01f, bass=s.get(DeWind,Preserve)*.01f;
    float rumble=0,body=0,difference=0,sub=0;
    for(int i=0;i<g.bins() && i*g.binHz()<1050;++i) {
        const float p=energy(x,i,g.channels);
        const float f=i*g.binHz();
        if(f<135) {
            rumble+=p;
            if(f<=65) sub+=p;
            if(g.channels==2) difference+=.25f*std::norm(x[0][i]-x[1][i]);
        } else body+=p;
    }
    const float bias=1.e-10f*g.length*g.length;
    const float ratio=rumble/(rumble+body+bias);
    const float side=bound(difference/(rumble+bias));
    const float turbulence=bound((rumble-bed_)/(rumble+bed_+bias));
    bed_=follow(bed_,rumble,430,g.hopMs());
    const float evidence=ratio+.18f*turbulence+.18f*side+.19f*sub/(rumble+bias);
    const float probable=smoothStep((evidence-(.44f-sense*.37f))/.49f);
    activity_=follow(activity_,probable,probable>activity_?9.f:(ratio<.17f?12.f:76.f),g.hopMs());
    const float current=smoothStep((ratio-.08f)/.5f);
    const float boundary=104+activity_*current*(94+155*sense+45*side);
    const float amount=s.mix(DeWind)*activity_*(.58f+.42f*current);
    for(int i=0;i<g.bins();++i) {
        const float f=i*g.binHz();
        if(f>boundary*1.65f) break;
        const float harmonic=pitch.harmonic(f,g.binHz());
        const float preserve=bound(bass*(.2f*bound(f/140)+.83f*harmonic));
        const float w=1-smoothStep((f-boundary*.27f)/(1.31f*boundary));
        const float scale=1-.986f*amount*w*(1-preserve)*bands.reduction[i];
        for(int ch=0;ch<g.channels;++ch) x[ch][i]*=scale;
    }
}
void Breath::process(Spectra& x,const Geometry& g,const Settings& s,const Bands& bands,
                     const Pitch& pitch) noexcept {
    float total=0,body=0,presence=0,air=0,logs=0;
    int count=0;
    for(int i=1;i<g.bins();++i) {
        const float f=i*g.binHz(),p=energy(x,i,g.channels);
        total+=p;
        if(f<470) body+=p;
        if(f>=750 && f<=4150) { presence+=p; logs+=std::log(p+1.e-15f); ++count; }
        if(f>5800) air+=p;
    }
    const float eps=1.e-13f;
    const float level=std::sqrt(4*total)/g.length;
    float flatness=count?std::exp(logs/count)/(presence/count+eps):0;
    const float voiced=std::max(pitch.confidence,bound(1.7f*body/(eps+total)));
    voicePeak_=std::max(voicePeak_*std::exp(-g.hopMs()/2200),level*(.4f+.6f*voiced));
    const float levelRatio=level/std::max(.023f,voicePeak_);
    const float sensitivity=s.get(DeBreath,Sensitivity)*.01f;
    const float noiseLike=smoothStep((flatness-.12f+.10f*sensitivity)/.30f);
    const float levelPrior=1-smoothStep((levelRatio-(.24f+.28f*sensitivity))/.5f);
    const float airPrior=1-smoothStep((air/(total+eps)-.28f)*2.1f);
    const float audible=smoothStep((level-.00018f)/.0013f);
    const float attackProtection=level>3*previous_?.45f:1.f;
    previous_=level;
    float evidence=audible*noiseLike*(1-voiced)*levelPrior*airPrior*attackProtection;
    const float threshold=.51f-.38f*sensitivity;
    if(evidence>threshold) candidateMs_=std::min(1200.f,candidateMs_+g.hopMs());
    else candidateMs_=std::max(0.f,candidateMs_-2*g.hopMs());
    const float sustained=smoothStep((candidateMs_-(75-45*sensitivity))/45);
    const float target=sustained*smoothStep((evidence-.5f*threshold)/.55f);
    // Reopen for a pitched onset more quickly than for a pause. Never mute.
    const float release=voiced>.42f?std::min(12.f,s.get(DeBreath,Release)):s.get(DeBreath,Release);
    envelope_=follow(envelope_,target,target>envelope_?s.get(DeBreath,Attack):release,g.hopMs());
    const float amount=.89f*s.mix(DeBreath)*envelope_*(1-.82f*voiced);
    for(int i=0;i<g.bins();++i) {
        const float weight=.65f+.35f*smoothStep(i*g.binHz()/650.f);
        const float keep=1-amount*weight*bands.reduction[i];
        for(int c=0;c<g.channels;++c) x[c][i]*=keep;
    }
}
} // namespace nv
