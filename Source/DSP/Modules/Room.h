#pragma once
#include "DSP/Bands.h"

namespace nv {
// Online delayed normalized prediction with a decaying diffuse-tail model.
// Shared predictor across the stereo pair. No per-bin matrix inversion.
class Room {
    static constexpr int historyLength=20;
    static constexpr int maxTaps=12;
    std::array<Spectra,historyLength> past_{};
    std::array<Spectrum,maxTaps> weights_{};
    Curve late_{},peak_{},gain_{},newGain_{};
    Spectra predicted_{};
    int cursor_=0, frames_=0;
public:
    void reset() noexcept;
    void process(Spectra&,const Geometry&,const Settings&,const Bands&) noexcept;
};
} // namespace nv
