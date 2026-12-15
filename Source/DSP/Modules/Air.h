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
    float voicePeak_=0,previous_=0,envelope_=0,rise_=0;
    float candidateMs_=0,diffuseMs_=0,evidence_=0;
    float average_=0,floor_=0,contrast_=0;
    void updateRoom(float power,float relative,float step) noexcept;
public:
    void reset() noexcept { *this={}; }
    void preview(const float* left,const float* right,const Geometry&) noexcept;
    void process(Spectra&,const Geometry&,const Settings&,const Bands&,const Pitch&) noexcept;
};
} // namespace nv
