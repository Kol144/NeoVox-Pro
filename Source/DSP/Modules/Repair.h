#pragma once
#include "DSP/Common.h"

namespace nv {
class ClipRepair {
    float headroom_=1;
    static float rebuild(float*,int,const Geometry&,const Settings&) noexcept;
public:
    void reset() noexcept { headroom_=1; }
    void process(Stereo&,const Geometry&,const Settings&) noexcept;
};

class ClickRepair {
    std::array<float,maxLength+1> cumulative_{};
    void channel(float*,int,const Geometry&,const Settings&) noexcept;
public:
    void process(Stereo&,const Geometry&,const Settings&) noexcept;
};
} // namespace nv
