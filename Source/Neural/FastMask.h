#pragma once
#include "DSP/Common.h"

namespace nv {
class FastMask {
    Curve slow_{},floor_{},delta_{},previous_{},pitch_{},power_{},level_{};
    bool first_=true;
public:
    void prepare(const Geometry& g) noexcept;
    void reset() noexcept { first_=true; }
    float infer(const Spectrum& in,const Geometry& g,Spectrum& gains) noexcept;
};
} // namespace nv
