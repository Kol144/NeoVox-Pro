#include "Neural/Model.h"
#if NV_X64
#include <immintrin.h>
#ifdef _MSC_VER
#include <intrin.h>
#endif
#endif

namespace nv {
#if NV_X64
void matrixAVX(const float*,const float*,float*,int,int) noexcept;
#endif
namespace {
void matrixBase(const float* x,const float* w,float* sum,int rows,int cols) noexcept {
    for(int i=0;i<rows;++i,w+=cols) {
        const float a=x[i];
        int j=0;
#if NV_X64
        const __m128 s=_mm_set1_ps(a);
        for(;j+4<=cols;j+=4)
            _mm_storeu_ps(sum+j,_mm_add_ps(_mm_loadu_ps(sum+j),_mm_mul_ps(s,_mm_loadu_ps(w+j))));
#endif
        for(;j<cols;++j) sum[j]+=a*w[j];
    }
}
}
bool hasAVX2() noexcept {
#if NV_X64 && defined(_MSC_VER)
    int r[4]{};
    __cpuid(r,0);
    if(r[0]<7) return false;
    __cpuid(r,1);
    constexpr int needed=(1<<27)|(1<<28)|(1<<12);
    if((r[2]&needed)!=needed || (_xgetbv(0)&6)!=6) return false;
    __cpuidex(r,7,0);
    return (r[1]&(1<<5))!=0;
#elif NV_X64 && defined(__GNUC__)
    __builtin_cpu_init();
    return __builtin_cpu_supports("avx2") && __builtin_cpu_supports("fma");
#else
    return false;
#endif
}
Matrix selectMatrix(bool baseline) noexcept {
#if NV_X64
    if(!baseline && hasAVX2()) return matrixAVX;
#else
    (void)baseline;
#endif
    return matrixBase;
}
} // namespace nv
