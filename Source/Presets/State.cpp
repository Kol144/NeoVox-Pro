#include "Presets/State.h"
#include <bit>
#include <cmath>

namespace nv::codec {
namespace {
using U32 = uint32_t;
constexpr U32 magic=0x3158564e; // NVX1
constexpr U32 version=1;
static_assert(sizeof(float)==sizeof(U32));
static_assert(2*numParams*8+128 < limit);
U32 read(const unsigned char* ptr) {
    return U32(ptr[0]) | (U32(ptr[1])<<8) | (U32(ptr[2])<<16) | (U32(ptr[3])<<24);
}
void write(unsigned char* ptr,U32 word) {
    for (int i=0;i<4;i++) ptr[i]=static_cast<unsigned char>(word>>(i*8));
}
U32 checksum(std::span<const unsigned char> s) {
    U32 crc=~0u;
    for (unsigned char b:s) {
        crc ^= b;
        for (int i=0;i<8;i++) crc=(crc>>1) ^ ((0u-(crc&1u))&0xedb88320u);
    }
    return ~crc;
}
using Field=int DisplayOptions::*;
struct Rule { Field field; int min, max; };
using D=DisplayOptions;
constexpr Rule fields[]={
    {&D::width,840,3840},{&D::height,560,2400},{&D::theme,0,4},{&D::language,0,1},
    {&D::advanced,0,1},{&D::selected,0,moduleCount-1},{&D::resolution,0,3},
    {&D::smoothing,0,3},{&D::speed,0,2},{&D::zoom,0,2},{&D::view,0,4},
    {&D::history,0,3},{&D::curves,1,7}
};
}
Packet encode(const Session& s,bool preset) noexcept {
    Packet p;
    auto put=[&](U32 v) { write(&p.bytes[p.size],v); p.size+=4; };
    put(magic); put(version); put(0); put(0);
    put(preset ? 1 : 2);
    if (!preset) {
        put(s.bank);
        for (const Rule& f:fields) put(s.ui.*(f.field));
    }
    for (int bank=0;bank<(preset?1:2);++bank) {
        const Settings& cfg=preset?s.current():s.banks[bank];
        const size_t countAt=p.size;
        put(0);
        U32 count=0;
        for (int i=0;i<numParams;++i) if(validId(i)) {
            put(i);
            put(std::bit_cast<U32>(cfg[i]));
            ++count;
        }
        write(p.bytes.data()+countAt,count);
    }
    write(p.bytes.data()+8,U32(p.size));
    write(p.bytes.data()+12,checksum(p.data().subspan(headerSize)));
    return p;
}
size_t declaredSize(std::span<const unsigned char> header) noexcept {
    if (header.size()<headerSize || read(header.data())!=magic || read(header.data()+4)!=version)
        return 0;
    size_t n=read(header.data()+8);
    return n>=headerSize+8 && n<=limit && n%4==0 ? n : 0;
}
bool decode(std::span<const unsigned char> bytes,Session& out,bool preset) noexcept {
    if (bytes.empty() || declaredSize(bytes)!=bytes.size()
        || checksum(bytes.subspan(headerSize))!=read(bytes.data()+12)) return false;
    size_t pos=headerSize;
    auto next=[&]() { U32 n=read(bytes.data()+pos); pos+=4; return n; };
    if (next()!=(preset ? 1u : 2u)) return false;
    Session tmp;
    if (!preset) {
        if (pos+(1+std::size(fields))*4>bytes.size()) return false;
        U32 bank=next();
        if (bank>1) return false;
        tmp.bank=int(bank);
        for (const Rule& f:fields) {
            U32 v=next();
            if (v<U32(f.min)||v>U32(f.max)) return false;
            tmp.ui.*(f.field)=int(v);
        }
    }
    for (int bank=0;bank<(preset?1:2);++bank) {
        if (pos+4>bytes.size()) return false;
        const U32 count=next();
        if (!count || count>numParams || count*8>bytes.size()-pos) return false;
        std::array<bool,numParams> seen{};
        for (U32 n=0;n<count;++n) {
            U32 key=next();
            auto value=std::bit_cast<float>(next());
            if (key>=numParams || !validId(int(key)) || seen[key] || !std::isfinite(value)
                || specs()[key].clamp(value)!=value) return false;
            seen[key]=true;
            tmp.banks[bank].values[key]=value;
        }
    }
    if (pos!=bytes.size()) return false;
    if (preset) out.current()=tmp.banks[0];
    else out=tmp;
    return true;
}
} // namespace nv::codec
