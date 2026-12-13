#pragma once
#include <array>
#include <cstdint>
#include <string_view>

namespace nv {
enum Module : int { DeClip, DeClick, DeHum, DeWind, Denoise, DeReverb, Isolation, DeBleed, DeBreath, moduleCount };
enum class Quality : int { Eco, Balanced, Ultra, Live };
inline constexpr std::array<std::string_view, moduleCount> moduleNames{
    "DeClip","DeClick","DeHum","DeWind","Denoise","DeReverb","Voice Isolation","DeBleed","DeBreath"};
inline constexpr std::array<std::string_view, 4> qualities{"Eco","Balanced","Ultra","Live"};

// Stable ABI. Gaps are reserved for later revisions.
enum Global : int {
    MasterBypass = 0, MasterMix, Profile, Order, LevelMatch, Trim,
    Crossovers = 8, BandDepth = 16, BandEnabled = 22, BandSolo = 28, ModuleBase = 40
};
enum Control : int {
    Enabled, Bypass, Amount, Wet, Sensitivity, Preserve, Smooth, Threshold,
    Mode, Frequency, Harmonics, Bandwidth, Attack, Release, Duration, Spare, stride
};
constexpr int id(Module m, Control c) { return ModuleBase + m * int(stride) + c; }
constexpr int numParams = ModuleBase + moduleCount * int(stride);
constexpr int permutations = 362880;
using Chain = std::array<Module, moduleCount>;
using BandEdges = std::array<float, 5>;
constexpr BandEdges defaultEdges{100, 300, 1000, 3000, 8000};
constexpr Chain recommended{DeClip, DeClick, DeHum, DeWind, Denoise, DeReverb, Isolation, DeBleed, DeBreath};
enum class Unit : unsigned char { None, Percent, Hz, dB, Ms, Toggle, Quality, HumMode, ClipMode, Integer };
struct Spec {
    std::string_view name{};
    Unit unit{};
    float low{}, high{}, initial{};
    bool valid() const noexcept { return !name.empty(); }
    int steps() const noexcept;
    float clamp(float value) const noexcept;
    float plain(double normalized) const noexcept;
    double normalize(float plain) const noexcept;
};
const std::array<Spec, numParams>& specs() noexcept;
inline bool validId(int i) noexcept { return i >= 0 && i < numParams && specs()[i].valid(); }
std::string_view unitText(Unit unit) noexcept;
Chain decodeOrder(int code) noexcept;
int encodeOrder(const Chain& chain) noexcept;

struct Settings {
    std::array<float, numParams> values{};
    Settings() noexcept;
    float operator[](int param) const noexcept { return values[param]; }
    float get(Module m, Control c) const noexcept { return values[id(m,c)]; }
    bool active(Module m) const noexcept { return get(m,Enabled) > .5f && get(m,Bypass) < .5f; }
    float mix(Module m) const noexcept { return active(m) ? get(m,Wet) * get(m,Amount) * .0001f : 0.f; }
    Quality quality() const noexcept { return Quality(int(values[Profile])); }
    Chain order() const noexcept { return decodeOrder(int(values[Order])); }
    void set(int param, float value) noexcept;
    void set(Module m, Control c, float value) noexcept { set(id(m,c), value); }
    BandEdges edges(double sampleRate) const noexcept;
    bool operator==(const Settings&) const = default;
};
} // namespace nv
