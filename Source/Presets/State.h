#pragma once
#include "Plugin/Parameters.h"
#include <cstddef>
#include <span>

namespace nv {
struct DisplayOptions {
    int width=1160, height=754, theme=0, language=0, advanced=0, selected=Denoise;
    int resolution=1, smoothing=1, speed=1, zoom=0, view=0, history=1, curves=3;
    bool operator==(const DisplayOptions&) const = default;
};
struct Session {
    Settings banks[2]{};
    int bank=0;
    DisplayOptions ui{};
    Settings& current() { return banks[bank]; }
    const Settings& current() const { return banks[bank]; }
    bool operator==(const Session&) const = default;
};
namespace codec {
// Little-endian, keyed float records. No paths, executable data, object graphs or external references.
constexpr size_t limit = 8192;
constexpr size_t headerSize = 16;
struct Packet {
    std::array<unsigned char,limit> bytes{};
    size_t size=0;
    std::span<const unsigned char> data() const { return {bytes.data(),size}; }
};
Packet encode(const Session&, bool preset=false) noexcept;
size_t declaredSize(std::span<const unsigned char> header) noexcept;
bool decode(std::span<const unsigned char>,Session&,bool preset=false) noexcept;
} // namespace codec
} // namespace nv
