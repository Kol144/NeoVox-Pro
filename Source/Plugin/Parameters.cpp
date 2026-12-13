#include "Plugin/Parameters.h"
#include <algorithm>
#include <cmath>

namespace nv {
namespace {
constexpr auto makeSpecs() {
    using U = Unit;
    std::array<Spec, numParams> a{};
    a[MasterBypass] = {"Bypass", U::Toggle,0,1,0};
    a[MasterMix] = {"Global mix", U::Percent,0,100,100};
    a[Profile] = {"Quality", U::Quality,0,3,1};
    a[Order] = {"Chain order", U::Integer,0,permutations-1,0};
    a[LevelMatch] = {"Level match", U::Toggle,0,1,0};
    a[Trim] = {"Output", U::dB,-24,12,0};
    for (int i=0; i<5; ++i)
        a[Crossovers+i] = {"Crossover", U::Hz,20,22000,defaultEdges[i]};
    for (int i=0; i<6; ++i) {
        a[BandDepth+i] = {"Reduction", U::Percent,0,100,100};
        a[BandEnabled+i] = {"Band active", U::Toggle,0,1,1};
        a[BandSolo+i] = {"Band solo", U::Toggle,0,1,0};
    }
    for (auto m : recommended) {
        a[id(m,Enabled)] = {"Active", U::Toggle,0,1,m == Denoise ? 1.f : 0.f};
        a[id(m,Bypass)] = {"Bypass", U::Toggle,0,1,0};
        a[id(m,Amount)] = {"Amount", U::Percent,0,100, m==Denoise ? 62.f : 65.f};
        a[id(m,Wet)] = {"Mix", U::Percent,0,100,100};
        if (m != DeHum && m != DeClip)
            a[id(m,Sensitivity)] = {"Sensitivity", U::Percent,0,100,50};
        if (m == DeWind || m == Denoise || m == Isolation || m == DeReverb || m == DeBleed)
            a[id(m,Preserve)] = {"Preserve", U::Percent,0,100,45};
    }
    a[id(DeClip,Mode)] = {"Detection", U::ClipMode,0,1,0};
    a[id(DeClip,Threshold)] = {"Ceiling", U::dB,-36,0,-1};
    a[id(DeClick,Duration)] = {"Maximum length", U::Ms,.05f,3,.75f};
    a[id(DeHum,Mode)] = {"Mains", U::HumMode,0,3,0};
    a[id(DeHum,Frequency)] = {"Fundamental", U::Hz,35,180,50};
    a[id(DeHum,Harmonics)] = {"Harmonics", U::Integer,1,10,5};
    a[id(DeHum,Bandwidth)] = {"Bandwidth", U::Hz,.4f,10,2.2f};
    a[id(Denoise,Smooth)] = {"Smoothing", U::Percent,0,100,25};
    a[id(Denoise,Threshold)] = {"Noise floor", U::dB,-90,-24,-65};
    a[id(DeReverb,Release)] = {"Decay", U::Ms,120,1800,550};
    a[id(DeBreath,Attack)] = {"Attack", U::Ms,5,170,32};
    a[id(DeBreath,Release)] = {"Release", U::Ms,15,500,130};
    return a;
}
constexpr auto descriptors = makeSpecs();
constexpr std::array<int,10> factorial{1,1,2,6,24,120,720,5040,40320,362880};
}
const std::array<Spec,numParams>& specs() noexcept { return descriptors; }

int Spec::steps() const noexcept {
    return unit >= Unit::Toggle ? int(high - low) : 0;
}
float Spec::clamp(float value) const noexcept {
    if (!std::isfinite(value)) return initial;
    value = std::clamp(value,low,high);
    return steps() ? std::round(value) : value;
}
float Spec::plain(double normalized) const noexcept {
    if (!valid() || !std::isfinite(normalized)) return initial;
    return clamp(float(low + (high-low) * std::clamp(normalized,0.,1.)));
}
double Spec::normalize(float value) const noexcept {
    return valid() ? std::clamp((double(clamp(value))-low)/(double(high)-low),0.,1.) : 0.;
}
std::string_view unitText(Unit unit) noexcept {
    switch (unit) {
        case Unit::Percent: return "%";
        case Unit::Hz: return "Hz";
        case Unit::dB: return "dB";
        case Unit::Ms: return "ms";
        default: return {};
    }
}

Chain decodeOrder(int code) noexcept {
    Chain pool = recommended, result{};
    code = std::clamp(code,0,permutations-1);
    for (int i=0; i<moduleCount; ++i) {
        const int weight = factorial[moduleCount-1-i];
        const int n = code/weight;
        code %= weight;
        result[i]=pool[n];
        for (int j=n; j<moduleCount-1-i; ++j) pool[j]=pool[j+1];
    }
    return result;
}
int encodeOrder(const Chain& chain) noexcept {
    int code=0;
    for (int i=0; i<moduleCount; ++i) {
        if (chain[i] < 0 || chain[i] >= moduleCount) return 0;
        int n=0;
        for (int j=i+1; j<moduleCount; ++j) {
            if (chain[j]==chain[i]) return 0;
            n += chain[j]<chain[i];
        }
        code+=n*factorial[moduleCount-1-i];
    }
    return code;
}

Settings::Settings() noexcept {
    for (int i=0; i<numParams; ++i) values[i]=descriptors[i].initial;
}
void Settings::set(int p,float v) noexcept {
    if (validId(p)) values[p]=descriptors[p].clamp(v);
}
BandEdges Settings::edges(double sr) const noexcept {
    BandEdges result{};
    const float top=std::max(100.f,float(sr*.499));
    float prev=10;
    for (int i=0;i<5;++i) {
        // Preserve labels when host automation moves one crossover past its neighbour.
        result[i]=std::clamp(values[Crossovers+i],prev+5.f,top-5.f*(4-i));
        prev=result[i];
    }
    return result;
}
} // namespace nv
