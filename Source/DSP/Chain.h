#pragma once
#include "DSP/Modules/Hum.h"
#include "Performance/Telemetry.h"

namespace nv {
class ChainProcessor {
    Hum hum_;
    std::array<float,moduleCount> activity_{};
public:
    void reset() noexcept;
    void render(Stereo& frame,const Geometry& g,const Settings& s,Telemetry& meters) noexcept;
};
} // namespace nv
