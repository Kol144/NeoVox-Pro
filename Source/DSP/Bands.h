#pragma once
#include "DSP/Common.h"

namespace nv {
class Bands {
    struct Weight { unsigned char index=0; float next=0; };
    std::array<Weight,maxBins> weights_{};
    BandEdges lastEdges_{};
    float lastHz_{};
    int lastN_=0;
public:
    Curve reduction{},listen{};
    bool solo=false,active=false;
    void update(const Geometry& g,const Settings& s) noexcept;
    // Used for level metering, never applies a second EQ.
    void energy(const Spectra&, const Geometry&, std::array<float,6>&) const noexcept;
};
} // namespace nv
