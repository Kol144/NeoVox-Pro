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
    bool first_=true;
public:
    void reset() noexcept { first_=true; }
    void process(Spectra&,const Geometry&,const Settings&,const Bands&,const Speech&,const Pitch&) noexcept;
};
} // namespace nv
