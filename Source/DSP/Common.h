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
struct Geometry {
    int length=960, channels=2;
    float rate=48000;
    Quality quality=Quality::Balanced;
    int hop() const noexcept { return length/2; }
    int bins() const noexcept { return length/2+1; }
    float binHz() const noexcept { return rate/length; }
    float hopMs() const noexcept { return 1000.f*hop()/rate; }
    bool deep() const noexcept { return quality==Quality::Balanced || quality==Quality::Ultra; }
    int latency() const noexcept { return length*(deep()?2:1); }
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
