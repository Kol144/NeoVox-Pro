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
// Deep profiles already buffer two extra hops. Measure the rise in the dry
// channels separately so phase opposition never hides an incoming syllable.
void Breath::preview(const float* left,const float* right,const Geometry& g) noexcept {
    rise_=0;
    if(!g.deep()) return;
    float current=0,future=0;
    for(int ch=0;ch<g.channels;++ch) {
        const float* p=ch?right:left;
        for(int i=0;i<g.length;++i) {
            current+=p[i]*p[i];
            future+=p[i+g.length]*p[i+g.length];
        }
    }
    const float ratio=future/(current+1.e-10f*g.length*g.channels);
    rise_=smoothStep((ratio-2.25f)/7.75f);
}
void Breath::updateRoom(float power,float relative,float step) noexcept {
    // A continuous air conditioner in a pause should keep the same level.
    // Track a lower envelope in the breath band and look for a short rise
    // above it. A voiced phrase starts a fresh estimate of room tone.
    if(relative>.16f && diffuseMs_<65.f) {
        average_=floor_=contrast_=0;
    } else {
        const float input=power+1.e-11f;
        // Stabilise the estimate after long pauses. Short Live windows have
        // more variance, so integrate them over a slightly longer interval.
        const float bed=smoothStep((candidateMs_-420.f)/800.f);
        const float averageMs=11.f+12.f*bed+std::max(0.f,9.f-step);
        average_=average_>0?follow(average_,input,averageMs,step):input;
        const float time=average_<floor_?6.f+14.f*bed:3600.f-2400.f*bed;
        floor_=floor_>0?follow(floor_,average_,time,step):average_;
        const float lift=smoothStep((average_/floor_-1.44f-.26f*bed)/1.15f);
        contrast_=std::max(lift,contrast_*std::exp(-step/720.f));
    }
}
void Breath::process(Spectra& x,const Geometry& g,const Settings& s,const Bands& bands,
                     const Pitch& pitch) noexcept {
    float total=0,presence=0,air=0,logs=0,largest=0;
    int count=0;
    for(int i=1;i<g.bins();++i) {
        const float f=i*g.binHz(),p=energy(x,i,g.channels);
        total+=p;
        if(f>=500 && f<=3900) {
            presence+=p;
            logs+=std::log(p+1.e-16f);
            largest=std::max(largest,p);
            ++count;
        }
        if(f>4400) air+=p;
    }
    const float eps=1.e-12f, step=g.hopMs();
    const float level=std::sqrt(4*total)/g.length;
    const float sense=s.get(DeBreath,Sensitivity)*.01f;
    const float flat=count?std::exp(logs/count)/(presence/count+eps):0;
    const float mid=presence/(total+eps), high=air/(total+eps);
    // Compare with the local reading level, so a change of microphone gain
    // moves the reference and the candidate together. A noisy burst alone
    // must not establish a strong reference for subsequent syllables.
    voicePeak_=std::max(voicePeak_*std::exp(-step/2400),level*(.58f+.42f*pitch.confidence));
    const float relative=level/std::max(.0001f,voicePeak_);
    const float soft=1-smoothStep((relative-(.012f+.024f*sense))/(.023f+.05f*sense));
    const float clear=1-smoothStep((high-.055f-.045f*sense)/.24f);
    // Look for spread within the breath band even with low-frequency rumble.
    const float diffusion=smoothStep((flat-.033f)/.22f);
    const float spread=1-smoothStep((largest/(presence+eps)-.28f)/.43f);
    const float voiced=smoothStep((pitch.confidence-.60f)/.36f)*(1-.66f*diffusion*spread);
    const float texture=diffusion*spread*smoothStep(mid/.037f);
    const float audible=smoothStep((level-.000010f)/.00008f);
    // A longer, diffuse intake can rise well above its initial level. Relax the
    // level test only after a sustained mid-band energy, never on a new attack.
    const bool wide=texture>.21f && mid>.32f && high<.38f && voiced<.48f && relative<.48f;
    if(wide) diffuseMs_=std::min(500.f,diffuseMs_+step);
    else diffuseMs_=std::max(0.f,diffuseMs_-step*(high>.46f||voiced>.7f?7.f:1.75f));
    const float sustained=smoothStep((diffuseMs_-112.f)/52.f);
    const float full=sustained*smoothStep((mid-.16f)/.23f);
    const float quiet=std::max(soft,full*(1-smoothStep((relative-.31f)/.23f)));
    const float consonant=(1-clear)*(1-.82f*full);
    updateRoom(presence/(g.length*g.length),relative,step);
    const float candidate=audible*quiet*(1-consonant)*(1-.82f*voiced);
    const float support=candidate*texture;
    evidence_=follow(evidence_,support,support>evidence_?19.f:57.f,step);
    if(candidate>.17f && (support>.038f || evidence_>.19f))
        candidateMs_=std::min(3000.f,candidateMs_+step);
    else if(quiet<.4f || consonant>.7f)
        candidateMs_=0;
    else candidateMs_=std::max(0.f,candidateMs_-step*.48f);

    const float duration=smoothStep((candidateMs_-(82-60*sense))/35);
    const float diffuse=smoothStep((evidence_-(.115f-.105f*sense))/.217f);
    // A flat, sustained exhalation is ambiguous. Retain a very light action
    // there, and reserve full depth for events that stand out from the bed.
    const float depth=mix(.12f*sense,1.f,smoothStep(contrast_/.57f));
    const float target=duration*diffuse*audible*depth;
    const float onset=smoothStep((level/(previous_+.00001f)-1.6f)/1.7f);
    previous_=level;
    // Reopen promptly on a voiced onset or fricative. Else let the user's
    // recovery time control the natural tail of a sustained intake of air.
    const float protect=std::max({rise_,1-quiet,consonant,(.96f-.48f*diffuse*soft)*voiced,
                                  onset*(1-.65f*soft)});
    const float release=mix(s.get(DeBreath,Release),9.f,protect);
    const float wanted=target*(1-protect);
    envelope_=follow(envelope_,wanted,wanted>envelope_?s.get(DeBreath,Attack):release,step);
    const float amount=.89f*s.mix(DeBreath)*envelope_*(1-.93f*protect);
    for(int i=0;i<g.bins();++i) {
        const float weight=.93f+.07f*smoothStep(i*g.binHz()/620.f);
        const float keep=1-amount*weight*bands.reduction[i];
        for(int c=0;c<g.channels;++c) x[c][i]*=keep;
    }
}
} // namespace nv
