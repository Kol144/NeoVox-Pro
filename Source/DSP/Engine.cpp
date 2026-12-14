#include "DSP/Engine.h"
#include <chrono>
#include <cstring>
#include <numbers>
#if defined(__SSE__) || defined(_M_X64)
#include <xmmintrin.h>
#endif

namespace nv {
namespace {
struct FpGuard {
#if defined(__SSE__) || defined(_M_X64)
    unsigned saved=_mm_getcsr();
    FpGuard() noexcept { _mm_setcsr(saved|0x8040); }
    ~FpGuard() { _mm_setcsr(saved); }
#endif
};
}
struct Engine::State {
    Geometry g;
    ChainProcessor chain;
    History history{};
    Stereo dry{},wet{},frame{},overlap{};
    Samples window{};
    int fill=0,phase=0,nextPhase=-1;
    bool priming=false;
    float wetMix=1, makeUp=1, gainSmooth=1, smoothCoeff=1;
    float inEnergy=0,outEnergy=0;
    bool started=false,sleeping=false;

    void shift() noexcept {
        const int h=g.hop();
        for(auto& channel:history)
            std::memmove(channel.data(),channel.data()+h,(g.latency()-h)*sizeof(float));
        fill=phase=0;
        nextPhase=g.deep()?h/g.slots():-1;
    }
    void begin(const Settings& s,Telemetry& t) noexcept {
        for(int ch=0;ch<g.channels;++ch)
            std::copy_n(history[ch].data(),g.length,frame[ch].data());
        // Let the wet ramp finish before parking the processing chain.
        // Keep the delayed dry path and the overlap valid at every hop, so
        // returning from bypass cannot reveal a hole or an old frame.
        const bool asleep=(s[MasterBypass]>.5f || s[MasterMix]<=0) && wetMix<1.e-5f;
        if(asleep) {
            wetMix=0;
            if(!sleeping) {
                chain.reset();
                for(auto& a:t.activity) a.store(0,std::memory_order_relaxed);
                for(auto& a:t.reduction) a.store(0,std::memory_order_relaxed);
                t.humHz=0;t.voice=0;
            }
            for(int ch=0;ch<g.channels;++ch)
                for(int i=0;i<g.length;++i) frame[ch][i]*=window[i];
        } else {
            chain.begin(frame,g,s,t,window,history);
            chain.group(0,frame,g,t,window);
        }
        sleeping=asleep;
    }
    void step(const Settings& s,Telemetry& t) noexcept {
        // History [0,4h) stays immutable while [4h,5h) receives new input.
        // Fixed sample offsets, not callback sizes, schedule bounded work.
        const int net=g.networkPhases();
        if(phase<net) {
            const bool parked=!phase && sleeping && (s[MasterBypass]>.5f || s[MasterMix]<=0);
            const bool ran=!parked && chain.inferencePhase(phase,g,s,window,history,t);
            phase=ran?phase+1:net;
        } else if(phase==net) {
            begin(s,t);
            ++phase;
        } else {
            if(!sleeping) chain.group(1,frame,g,t,window);
            ++phase;
        }
        nextPhase=phase+1<g.slots()?(phase+1)*g.hop()/g.slots():-1;
    }
    void advance(const Settings& s,Telemetry& t) noexcept {
        if(priming) {
            priming=false;
            sleeping=wetMix==0;
            shift();
            return;
        }
        if(!g.spreadGroups()) {
            begin(s,t);
            if(!sleeping) chain.group(1,frame,g,t,window);
        }
        if(!sleeping) {
            chain.group(2,frame,g,t,window);
            chain.finish(frame,g,t,window);
        }
        const int h=g.hop();
        for(int ch=0;ch<g.channels;++ch)
            std::copy_n(history[ch].data(),h,dry[ch].data());
        double ei=0,eo=0;
        for(int ch=0;ch<g.channels;++ch) {
            for(int i=0;i<h;++i) {
                const float f=frame[ch][i]*window[i]+overlap[ch][i];
                wet[ch][i]=std::isfinite(f) ? f : dry[ch][i];
                overlap[ch][i]=frame[ch][i+h]*window[i+h];
                ei+=dry[ch][i]*dry[ch][i];
                eo+=wet[ch][i]*wet[ch][i];
            }
        }
        inEnergy=follow(inEnergy,float(ei/(h*g.channels)),450,g.hopMs());
        outEnergy=follow(outEnergy,float(eo/(h*g.channels)),450,g.hopMs());
        float ratio=1;
        if(s[LevelMatch]>.5f && inEnergy>1e-7f)
            ratio=std::clamp(std::sqrt(inEnergy/(outEnergy+1e-12f)),.5f,2.f);
        makeUp=follow(makeUp,ratio,120,g.hopMs());
        shift();
    }
};
Engine::Engine():state_(std::make_unique<State>()) { prepare(44100,2,Quality::Balanced); }
Engine::~Engine()=default;
bool Engine::validRate(double rate) noexcept { return std::isfinite(rate) && rate>=1000 && rate<=1500000; }
int Engine::latency() const noexcept { return state_->g.latency(); }
std::size_t Engine::storageBytes() const noexcept {
    return sizeof(*this)+sizeof(State)+state_->chain.heapBytes()+Monitor::heapBytes;
}
const Geometry& Engine::geometry() const noexcept { return state_->g; }
void Engine::prepare(double sr,int channels,Quality quality) {
    auto& p=*state_;
    p.g=Geometry::make(validRate(sr)?sr:48000,std::clamp(channels,1,2),quality);
    for(int i=0;i<p.g.length;++i) {
        double a=std::sin(std::numbers::pi*(i+.5)/p.g.length);
        p.window[i]=float(std::sin(std::numbers::pi*.5*a*a));
    }
    p.chain.prepare(p.g,meters);
    p.smoothCoeff=1-std::exp(-1.f/(.004f*p.g.rate));
    meters.latency=p.g.latency();
    meters.engineBytes=uint32_t(storageBytes());
    meters.sampleRate=p.g.rate;
    meters.quality=int(quality);
    reset();
}
void Engine::reset() noexcept {
    auto& p=*state_;
    for(auto& v:p.history) v.fill(0);
    for(auto* a:{&p.dry,&p.wet,&p.overlap}) for(auto& v:*a) v.fill(0);
    p.fill=p.phase=0;
    p.nextPhase=-1;
    p.priming=p.g.deep();
    p.makeUp=p.wetMix=p.gainSmooth=1;
    p.inEnergy=p.outEnergy=0;
    p.started=p.sleeping=false;
    meters.neuralFrames=0;
    meters.humHz=meters.voice=0;
    meters.sidechain=false;
    meters.block=0;meters.load=0;meters.blockMs=0;
    p.chain.reset();
    meters.inputPeak=meters.outputPeak=0;
    for(auto& a:meters.activity) a=0;
    for(auto& a:meters.reduction) a=0;
}

template<class T> void Engine::process(const T* const* src,T* const* dst,int count,
                                      const Settings& s,const T* reference,
                                      const T* secondReference,bool measure) noexcept {
    if(count<=0 || !dst) return;
    [[maybe_unused]] FpGuard guard;
    using Clock=std::chrono::steady_clock;
    const auto start=measure?Clock::now():Clock::time_point{};
    auto& p=*state_;
    const auto g=p.g;
    const bool bypass=s[MasterBypass]>.5f;
    const float wet=bypass?0.f:s[MasterMix]*.01f;
    const float trim=bypass?1.f:gain(s[Trim]);
    const bool display=meters.monitor.enabled.load(std::memory_order_relaxed);
    float inputPeak=0,outputPeak=0;
    if(!p.started) { p.gainSmooth=trim; p.wetMix=wet; p.started=true; }
    for(int i=0;i<count;++i) {
        const int index=g.latency()-g.hop()+p.fill;
        for(int c=0;c<g.channels;++c) {
            const float sample=src&&src[c]?sanitize(float(src[c][i])):0;
            inputPeak=std::max(inputPeak,std::abs(sample));
            p.history[c][index]=sample;
        }
        p.history[2][index]=reference?sanitize(float(reference[i])):0;
        p.history[3][index]=secondReference?sanitize(float(secondReference[i])):0;
        p.wetMix+=p.smoothCoeff*(wet-p.wetMix);
        p.gainSmooth+=p.smoothCoeff*(trim-p.gainSmooth);
        float rendered[2]{};
        for(int c=0;c<g.channels;++c) {
            const float dry=p.dry[c][p.fill];
            const float y=sanitize(mix(dry,p.wet[c][p.fill]*p.makeUp,p.wetMix)*p.gainSmooth);
            if(dst[c]) dst[c][i]=T(y);
            outputPeak=std::max(outputPeak,std::abs(y));
            rendered[c]=y;
        }
        if(display) {
            const int last=g.channels-1;
            meters.monitor.push({p.dry[0][p.fill],rendered[0],p.dry[last][p.fill],rendered[last]});
        }
        if(++p.fill==p.nextPhase) p.step(s,meters);
        if(p.fill==g.hop()) p.advance(s,meters);
    }
    const float decay=std::exp(-count/(g.rate*.25f));
    meters.inputPeak=std::max(inputPeak,meters.inputPeak.load(std::memory_order_relaxed)*decay);
    meters.outputPeak=std::max(outputPeak,meters.outputPeak.load(std::memory_order_relaxed)*decay);
    meters.sidechain=reference || secondReference;
    if(measure) meters.measure(count,std::chrono::duration<float,std::milli>(Clock::now()-start).count());
}
template void Engine::process(const float* const*,float* const*,int,const Settings&,const float*,const float*,bool) noexcept;
template void Engine::process(const double* const*,double* const*,int,const Settings&,const double*,const double*,bool) noexcept;
} // namespace nv
