#pragma once
#include "DSP/Modules/Isolation.h"

namespace nv {
class Bleed {
    std::array<Curve,2> power_{},refPower_{};
    Curve background_{},previous_{},prior_{};
    Spectrum refCross_{};
    std::array<Spectra,2> cross_{};
    bool first_=true;
    int referenceFrames_=0;
    void forgetReference() noexcept;
public:
    void reset() noexcept;
    void process(Spectra&,const Spectra& ref,const Geometry&,const Settings&,const Bands&,const Pitch&,const Speech&) noexcept;
};
} // namespace nv
