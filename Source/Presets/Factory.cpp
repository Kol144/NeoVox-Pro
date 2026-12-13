#include "Presets/Factory.h"

namespace nv {
namespace {
struct Stage { Module m; float strength; float wet=100; };
Settings build(Quality q,std::initializer_list<Stage> stages) {
    Settings s;
    s.set(Profile,float(q));
    s.set(Denoise,Enabled,0);
    for(auto stage:stages) {
        s.set(stage.m,Enabled,1);
        s.set(stage.m,Amount,stage.strength);
        s.set(stage.m,Wet,stage.wet);
    }
    return s;
}
}
const std::array<FactoryPreset,16>& factory() noexcept {
    using Q=Quality;
    static const std::array<FactoryPreset,16> all=[] {
        std::array<FactoryPreset,16> a{{
            {"Clean Vocals",Settings{}},
            {"Studio Vocals",build(Q::Ultra,{{DeClick,66},{Denoise,42},{DeReverb,26},{DeBreath,24}})},
            {"Rock Vocals",build(Q::Balanced,{{DeHum,64},{Denoise,38},{DeBleed,38}})},
            {"Metal Vocals",build(Q::Ultra,{{DeClick,58},{Denoise,33},{DeBleed,56},{DeBreath,18}})},
            {"Podcast Clean",build(Q::Balanced,{{DeClick,79},{Denoise,80},{DeReverb,42},{DeBreath,43}})},
            {"Streaming Voice",build(Q::Live,{{DeHum,74},{Denoise,74},{DeWind,40}})},
            {"Gaming Microphone",build(Q::Eco,{{DeClick,72},{DeWind,48},{Denoise,80}})},
            {"Noisy Room",build(Q::Balanced,{{Denoise,89},{DeReverb,46},{Isolation,25}})},
            {"Bedroom DeReverb",build(Q::Ultra,{{DeReverb,79},{Denoise,36}})},
            {"Live Vocals",build(Q::Live,{{DeWind,58},{Denoise,45},{DeBleed,44}})},
            {"Instrument Bleed Removal",build(Q::Balanced,{{DeBleed,86}})},
            {"Wind Reduction",build(Q::Balanced,{{DeWind,92},{Denoise,26}})},
            {"Electrical Hum Removal",build(Q::Eco,{{DeHum,94}})},
            {"Clipped Audio Repair",build(Q::Ultra,{{DeClip,88}})},
            {"Natural Voice",build(Q::Balanced,{{Denoise,32,86},{DeReverb,16,75}})},
            {"Maximum Restoration",build(Q::Ultra,{{DeClip,78},{DeClick,87},{DeHum,85},{DeWind,60},
                 {Denoise,92},{DeReverb,70},{Isolation,48},{DeBleed,38},{DeBreath,48}})}
        }};
        a[1].sound.set(DeClick,Sensitivity,32);
        for(int p:{2,3,9}) {
            a[p].sound.set(Denoise,Preserve,86);
            a[p].sound.set(DeBleed,Preserve,79);
            a[p].sound.set(BandDepth+4,72);
            a[p].sound.set(BandDepth+5,57);
        }
        a[3].sound.set(DeClick,Sensitivity,29);
        a[4].sound.set(DeBreath,Release,96);
        a[5].sound.set(Denoise,Smooth,36);
        a[6].sound.set(DeClick,Duration,.46f);
        a[7].sound.set(Denoise,Sensitivity,67);
        a[8].sound.set(DeReverb,Release,740);
        a[9].sound.set(DeWind,Preserve,72);
        a[10].sound.set(DeBleed,Sensitivity,66);
        a[11].sound.set(DeWind,Sensitivity,74);
        a[12].sound.set(DeHum,Harmonics,7);
        a[14].sound.set(Denoise,Preserve,85);
        a[14].sound.set(BandDepth+5,70);
        a[15].sound.set(MasterMix,87);
        return a;
    }();
    return all;
}
int findPreset(const Settings& s) noexcept {
    const auto& all=factory();
    for(int i=0;i<int(all.size());++i) if(s==all[i].sound) return i;
    return -1;
}
} // namespace nv
