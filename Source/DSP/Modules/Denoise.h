#pragma once
#include "DSP/Bands.h"
#include "Neural/Speech.h"

namespace nv {
class Denoiser {
    Curve prior_{};
    bool first_=true;
public:
    void reset() noexcept { first_=true; }
    void apply(Spectra& x,const Geometry& g,const Settings& s,const Bands& bands,const Speech& net) noexcept;
};
} // namespace nv
