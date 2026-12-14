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
using History=std::array<std::array<float,2*maxLength>,4>;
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
    bool spectral_=false;
    const float* monoGuide(const Geometry&,const History&,int offset) noexcept;
    void analyseSpeech(const Geometry&,const Samples&,const History&,Telemetry&) noexcept;
    void toTime(Stereo&,const Geometry&,const Samples&,bool final) noexcept;
    void toSpectrum(const Stereo&,const Geometry&,const Samples&) noexcept;
public:
    void prepare(const Geometry& g,Telemetry& meters);
    void reset() noexcept;
    std::size_t heapBytes() const noexcept { return fft_.heapBytes(); }
    // Returns a windowed frame, ready for synthesis.
    void render(Stereo& frame,const Geometry& g,const Settings& s,Telemetry& meters,
                const Samples& window,const History& history) noexcept;
};
} // namespace nv
