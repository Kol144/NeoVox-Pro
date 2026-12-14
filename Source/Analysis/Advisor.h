#pragma once
#include "Plugin/Parameters.h"
#include <span>

namespace nv {
struct Report {
    std::array<float,moduleCount> suggested{};
    std::array<float,6> noiseBands{};
    float voice=0,noiseDb=-120,humHz=0,humStrength=0,reverb=0,wind=0,changeDb=0,confidence=0;
    int clips=0,clicks=0;
    bool enough=false;
    bool hasAdvice() const noexcept;
    Settings apply(const Settings& start) const noexcept;
};
// Editor-side only. Does not write any settings or retain samples.
Report assess(std::span<const float> mono,double rate,const BandEdges& edges);
Report assessStereo(std::span<const float> left,std::span<const float> right,
                    double rate,const BandEdges& edges);
} // namespace nv
