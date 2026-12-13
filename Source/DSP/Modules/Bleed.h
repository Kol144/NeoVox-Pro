#pragma once
#include "DSP/Modules/Isolation.h"

namespace nv {
class Bleed {
    std::array<Curve,2> power_{};
    Curve refPower_{},background_{},previous_{},prior_{};
    Spectra cross_{};
    bool first_=true;
    int referenceFrames_=0;
public:
    void reset() noexcept;
    void process(Spectra&,const Spectrum& ref,const Geometry&,const Settings&,const Bands&,const Pitch&) noexcept;
};
} // namespace nv
