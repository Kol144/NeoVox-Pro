#pragma once
#include "DSP/Modules/Isolation.h"

namespace nv {
class Wind {
    float bed_=0,activity_=0;
public:
    void reset() noexcept { bed_=activity_=0; }
    void process(Spectra&,const Geometry&,const Settings&,const Bands&,const Pitch&) noexcept;
};

class Breath {
    float voicePeak_=0,candidateMs_=0,envelope_=0,previous_=0;
public:
    void reset() noexcept { voicePeak_=candidateMs_=envelope_=previous_=0; }
    void process(Spectra&,const Geometry&,const Settings&,const Bands&,const Pitch&) noexcept;
};
} // namespace nv
