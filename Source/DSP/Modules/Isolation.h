#pragma once
#include "DSP/Bands.h"
#include "Neural/Speech.h"

namespace nv {
struct Pitch {
    float hz=0, confidence=0;
    float harmonic(float f,float bin) const noexcept;
    void detect(const float* x,const Geometry&) noexcept;
};
class Isolator {
    Curve prior_{},target_{};
    // A circular histogram of stereo directions with decaying evidence.
    struct Vote { float diagonal=0,cross=0,energy=0; };
    static constexpr int sectors=32;
    std::array<Vote,sectors> direct_{};
    struct Projection { float left=.5f,cross=.5f,strength=0; };
    Projection direction(const Spectra&,const Geometry&,const Speech&,const Pitch&) noexcept;
    bool first_=true;
public:
    void reset() noexcept { first_=true;direct_={}; }
    void process(Spectra&,const Geometry&,const Settings&,const Bands&,const Speech&,const Pitch&) noexcept;
};
} // namespace nv
