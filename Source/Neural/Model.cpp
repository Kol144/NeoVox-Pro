#include "Neural/Model.h"
#include "DfnMap.h"
#include <cstdint>
#include <bit>
#if defined(_MSC_VER)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
extern "C" const float nv_dfn_weights[];
#endif

namespace nv {
namespace {
const float* verifyWeights() noexcept {
    static_assert(sizeof(float)==4 && std::endian::native==std::endian::little);
#if defined(_MSC_VER)
    HMODULE module=nullptr;
    static const char moduleAnchor=0;
    if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCWSTR>(&moduleAnchor),&module)) return nullptr;
    auto resource=FindResourceW(module,MAKEINTRESOURCEW(22441),MAKEINTRESOURCEW(10));
    if(!resource || SizeofResource(module,resource)!=weights::bytes) return nullptr;
    const auto* ptr=static_cast<const float*>(LockResource(LoadResource(module,resource)));
    if(!ptr || reinterpret_cast<uintptr_t>(ptr)%alignof(float)) return nullptr;
#else
    const auto* ptr=nv_dfn_weights;
#endif
    const auto* b=reinterpret_cast<const unsigned char*>(ptr);
    uint32_t table[256]{};
    for(uint32_t n=0;n<256;n++) {
        uint32_t v=n;
        for(int i=0;i<8;i++) v=(v>>1)^((0u-(v&1u))&0xedb88320u);
        table[n]=v;
    }
    uint32_t crc=~0u;
    for(size_t n=0;n<weights::bytes;++n) crc=(crc>>8)^table[(crc^b[n])&255];
    return ~crc==weights::crc ? ptr : nullptr;
}
}
std::size_t modelBytes() noexcept { return weights::bytes; }
const float* modelData() noexcept {
    static const float* const validated=verifyWeights();
    return validated;
}
} // namespace nv
