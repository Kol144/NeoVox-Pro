#include "Neural/Model.h"
#include <immintrin.h>

namespace nv {
void matrixAVX(const float* x,const float* w,float* sum,int rows,int cols) noexcept {
    for(int i=0;i<rows;++i,w+=cols) {
        int j=0;
        const auto v=_mm256_broadcast_ss(x+i);
        for(;j+8<=cols;j+=8)
            _mm256_storeu_ps(sum+j,_mm256_fmadd_ps(v,_mm256_loadu_ps(w+j),_mm256_loadu_ps(sum+j)));
        for(;j<cols;++j) sum[j]+=x[i]*w[j];
    }
}
} // namespace nv
