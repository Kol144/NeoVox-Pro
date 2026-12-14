#pragma once
#include "DSP/Modules/Hum.h"
#include "DSP/Modules/Denoise.h"
#include "Performance/Telemetry.h"
#include "DSP/Modules/Room.h"
#include "DSP/Modules/Repair.h"
#include "DSP/Modules/Air.h"
#include "DSP/Modules/Bleed.h"
#include "DSP/Modules/Isolation.h"

namespace nv {
using History=std::array<std::array<float,5*maxLength/2>,4>;
class ChainProcessor {
    Transform fft_;
    Spectra spectrum_{},guide_{};
    Samples mono_{};
    Bands bands_;
    Hum hum_;
    ClipRepair clip_;
    ClickRepair click_;
    Speech speech_;
    Denoiser denoiser_;
    Room room_;
    Isolator isolation_;
    Pitch pitch_;
    Wind wind_;
    Breath breath_;
    Bleed bleed_;
    Spectra beforeSpec_{};
    Stereo beforeTime_{};
    std::array<float,moduleCount> activity_{};
    bool spectral_=false,show_=false;
    std::array<float,6> original_{};
    Chain order_{};
    Settings settings_,full_;
    const float* monoGuide(const Geometry&,const History&,int offset) noexcept;
    void toTime(Stereo&,const Geometry&,const Samples&,bool final) noexcept;
    void toSpectrum(const Stereo&,const Geometry&,const Samples&) noexcept;
public:
    void prepare(const Geometry& g,Telemetry& meters);
    void reset() noexcept;
    std::size_t heapBytes() const noexcept { return fft_.heapBytes(); }
    bool inferencePhase(int phase,const Geometry&,const Settings&,const Samples&,
                        const History&,Telemetry&) noexcept;
    // Latch the order and controls once. Three consecutive groups preserve
    // both the user chain and the current time/frequency domain.
    void begin(Stereo&,const Geometry&,const Settings&,Telemetry&,const Samples&,const History&) noexcept;
    void group(int index,Stereo&,const Geometry&,Telemetry&,const Samples&) noexcept;
    void finish(Stereo&,const Geometry&,Telemetry&,const Samples&) noexcept;
};
} // namespace nv
