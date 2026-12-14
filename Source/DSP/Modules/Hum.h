#pragma once
#include "DSP/Common.h"

namespace nv {
class Hum {
    struct Tracker {
        std::complex<double> phase{1,0};
        std::array<std::complex<double>,2> amplitude{};
        float offset=0, strength=0;
        void analyse(const Stereo&, const Geometry&, double hz, float rms) noexcept;
    };
    struct Biquad { double s1{},s2{}; };
    Tracker hz50_,hz60_;
    std::array<std::array<Biquad,10>,2> filters_{};
    std::array<float,10> strength_{};
    float meanPower_{};
    float frequency_{}, confidence_{};
    int lastMode_=-1;
public:
    void reset() noexcept { *this=Hum{}; }
    float frequency() const noexcept { return confidence_>.12f ? frequency_ : 0.f; }
    void process(Stereo& x,const Geometry& g,const Settings& settings) noexcept;
};
} // namespace nv
