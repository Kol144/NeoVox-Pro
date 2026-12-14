#include "Neural/Model.h"
#include <immintrin.h>

namespace nv {
namespace {
// Keep all outputs of the short convolution and embedding projections
// in vector registers. FMA accumulation follows the original row order.
template<int N>
void shortProjection(const float* x,const float* w,float* sum,int rows) noexcept {
    __m256 accumulators[N];
    for(int k=0;k<N;++k) accumulators[k]=_mm256_loadu_ps(sum+k*8);
    for(int i=0;i<rows;++i,w+=8*N) {
        const auto v=_mm256_broadcast_ss(x+i);
        for(int k=0;k<N;++k)
            accumulators[k]=_mm256_fmadd_ps(v,_mm256_loadu_ps(w+k*8),accumulators[k]);
    }
    for(int k=0;k<N;++k) _mm256_storeu_ps(sum+k*8,accumulators[k]);
}
}
void matrixAVX(const float* x,const float* w,float* sum,int rows,int cols) noexcept {
    if(cols==64) return shortProjection<8>(x,w,sum,rows);
    if(cols==32) return shortProjection<4>(x,w,sum,rows);
    if(cols==16) return shortProjection<2>(x,w,sum,rows);
    for(int i=0;i<rows;++i,w+=cols) {
        int j=0;
        const auto v=_mm256_broadcast_ss(x+i);
        for(;j+8<=cols;j+=8)
            _mm256_storeu_ps(sum+j,_mm256_fmadd_ps(v,_mm256_loadu_ps(w+j),_mm256_loadu_ps(sum+j)));
        for(;j<cols;++j) sum[j]+=x[i]*w[j];
    }
}
} // namespace nv
