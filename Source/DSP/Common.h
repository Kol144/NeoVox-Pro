#pragma once
#include "DSP/Transform.h"
#include "Plugin/Parameters.h"
#include <algorithm>
#include <cmath>

namespace nv {
constexpr int maxLength=3840;
constexpr int maxBins=maxLength/2+1;
using Samples=std::array<float,maxLength>;
using Spectrum=std::array<Complex,maxBins>;
using Curve=std::array<float,maxBins>;
using Stereo=std::array<Samples,2>;
using Spectra=std::array<Spectrum,2>;

inline float bound(float x) noexcept { return std::clamp(x,0.f,1.f); }
inline float mix(float a,float b,float p) noexcept { return a+p*(b-a); }
inline float db(float x) noexcept { return 20.f*std::log10(std::max(x,1e-8f)); }
inline float gain(float dbFS) noexcept { return std::exp(dbFS*.115129255f); }
inline float sanitize(float x) noexcept { return std::isfinite(x) ? std::clamp(x,-32.f,32.f) : 0.f; }
inline float smoothStep(float x) noexcept { x=bound(x); return x*x*(3-2*x); }
inline float follow(float previous,float target,float timeMs,float stepMs) noexcept {
    return target + (previous-target)*std::exp(-stepMs/std::max(.01f,timeMs));
}
// Attack/release pair for per-bin envelopes. Compute exponentials only once
// per frame, even when several thousand bins share the same time constants.
struct Envelope {
    float up,down;
    Envelope(float stepMs,float attackMs,float releaseMs) noexcept
        :up(std::exp(-stepMs/attackMs)),down(std::exp(-stepMs/releaseMs)) {}
    float operator()(float previous,float target) const noexcept {
        return target+(previous-target)*(target>previous?up:down);
    }
};
struct Geometry {
    int length=960, channels=2;
    float rate=48000;
    Quality quality=Quality::Balanced;
    int hop() const noexcept { return length/2; }
    int bins() const noexcept { return length/2+1; }
    float binHz() const noexcept { return rate/length; }
    float hopMs() const noexcept { return 1000.f*hop()/rate; }
    bool deep() const noexcept { return quality==Quality::Balanced || quality==Quality::Ultra; }
    bool dual() const noexcept { return quality==Quality::Ultra && channels==2; }
    int networkPhases() const noexcept { return deep()?(dual()?6:3):1; }
    // Avoid squeezing two heavy neural phases into one 64-sample block.
    // On shorter hops the final three groups fit better at a single boundary.
    bool spreadGroups() const noexcept { return deep() && hop()>=64*(networkPhases()+3); }
    int slots() const noexcept { return networkPhases()+(spreadGroups()?3:1); }
    // Deep modes reserve two hops of future context and one hop of CPU
    // scheduling beyond the synthesis window. Fast modes run synchronously.
    int latency() const noexcept { return deep()?5*hop():length; }
    static Geometry make(double sr,int channels,Quality q) noexcept {
        int n=(int(std::lround(sr*.01)))*2;
        if (q==Quality::Live || q==Quality::Eco) {
            const int multiplier=sr>96000 ? 4 : (sr>48000 ? 2 : 1);
            n=(q==Quality::Live ? 384:768)*multiplier;
            if(sr<=32000) n=(q==Quality::Live ? 192 : 384);
        }
        n=std::clamp(n,64,maxLength);
        while(!Transform::supported(n)) n-=2;
        return {n,channels,float(sr),q};
    }
};
} // namespace nv
