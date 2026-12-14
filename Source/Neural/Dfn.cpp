#include "Neural/Dfn.h"
#include "DfnMap.h"
#include <algorithm>
#include <cmath>

namespace nv {
namespace {
using namespace weights;
inline float relu(float x) noexcept { return std::max(x,0.f); }
inline float sigmoid(float x) noexcept { return 1.f/(1.f+std::exp(-std::clamp(x,-70.f,70.f))); }
void addSkip(float* dst,const float* skip,int count,const float* scale,const float* bias) noexcept {
    for(int f=0;f<count;++f)
        for(int k=0;k<64;++k)
            dst[64*f+k]+=relu(scale[k]*skip[64*f+k]+bias[k]);
}
}

Dfn::Dfn(bool baseline) noexcept :w_(modelData()),gemv_(selectMatrix(baseline)) {}
void Dfn::reset() noexcept {
    frame_=0;
    for(auto& x:states_) x.fill(0);
    for(auto& x:erbs_) x.fill(0);
    for(auto& x:fft_) x.fill(0);
    for(auto& x:c0_) x.fill(0);
}

void Dfn::grouped(const float* x,float* y,int groups,int rows,int cols,
                  size_t offset,bool activate) noexcept {
    const auto* kernel=w_+offset;
    for(int group=0;group<groups;++group) {
        std::fill_n(y,cols,0.f);
        gemv_(x,kernel,y,rows,cols);
        if(activate) for(int j=0;j<cols;++j) y[j]=relu(y[j]);
        y+=cols; x+=rows; kernel+=rows*cols;
    }
}

void Dfn::gru(const float* x,int index,size_t w,size_t r,size_t b) noexcept {
    auto& h=states_[index];
    alignas(32) float scratch[1536];
    std::copy_n(w_+b,1536,scratch);
    float* recurrent=scratch+768;
    gemv_(x,w_+w,scratch,256,768);
    gemv_(h.data(),w_+r,recurrent,256,768);
    // ONNX order [update,reset,candidate], linear_before_reset=1.
    for(int i=0;i<256;++i) {
        const float z=sigmoid(scratch[i]+recurrent[i]);
        const float resetGate=sigmoid(scratch[i+256]+recurrent[i+256]);
        const float candidate=std::tanh(scratch[i+512]+resetGate*recurrent[i+512]);
        h[i]=candidate+z*(h[i]-candidate);
    }
}

// Depthwise frequency convolution and pointwise projection. A negative step
// denotes the twofold upsampling transposed convolution of the ERB decoder.
template<int step>
void Dfn::conv(const float* x,float* y,int bins,size_t filter,size_t kernel,size_t bias) noexcept {
    static_assert(step==1 || step==2 || step==-2);
    const int n=step<0?bins*2:bins/step;
    for(int f=0;f<n;++f) {
        alignas(32) float sums[64]{};
        for(int k=0;k<3;++k) {
            const int pos=step<0?f+1-k:f*step+k-1;
            if(step<0 && pos%2) continue;
            const int loc=step<0?pos/2:pos;
            if(loc<0 || loc>=bins) continue;
            for(int j=0;j<64;++j) sums[j]+=x[loc*64+j]*w_[filter+k*64+j];
        }
        std::copy_n(w_+bias,64,y);
        gemv_(sums,w_+kernel,y,64,64);
        for(int j=0;j<64;++j) y[j]=relu(y[j]);
        y+=64;
    }
}

void Dfn::encode() noexcept {
    for(int f=0;f<32;++f) {
        float* v=e0_.data()+64*f;
        std::copy_n(w_+encConv0Bias,64,v);
        for(int t=0;t<3;++t) for(int k=0;k<3;++k) {
            int b=f+k-1;
            if(b<0 || b>=32) continue;
            const float a=erbs_[t][b];
            const auto* w=w_+encConv0+(t*3+k)*64;
            for(int j=0;j<64;++j) v[j]+=a*w[j];
        }
        for(int j=0;j<64;++j) v[j]=relu(v[j]);
    }
    conv<2>(e0_.data(),e1_.data(),32,encConv1,encConv2,encConv2Bias);
    conv<2>(e1_.data(),e2_.data(),16,encConv3,encConv4,encConv4Bias);
    conv<1>(e2_.data(),e3_.data(),8,encConv5,encConv6,encConv6Bias);
    auto& latest=c0_[frame_];
    for(int f=0;f<96;++f) {
        alignas(32) float accum[64]{};
        for(int t=0;t<3;++t) for(int k=0;k<3;++k) {
            const int b=f+k-1;
            if(b<0 || b>=96) continue;
            const auto* w=w_+encConv7+(t*3+k)*64;
            for(int j=0;j<32;++j) {
                accum[j]+=fft_[t][b]*w[j];
                accum[j+32]+=fft_[t][b+96]*w[j+32];
            }
        }
        auto* v=latest.data()+f*64;
        std::copy_n(w_+encConv8Bias,64,v);
        gemv_(accum,w_+encConv8,v,64,64);
        for(int j=0;j<64;++j) v[j]=relu(v[j]);
    }
    conv<2>(latest.data(),c1_.data(),96,encConv9,encConv10,encConv10Bias);
    Embedding merged;
    grouped(c1_.data(),merged.data(),32,96,16,encLinear0);
    for(int i=0;i<512;++i) merged[i]+=e3_[i];
    Hidden input;
    grouped(merged.data(),input.data(),16,32,16,encLinear1);
    gru(input.data(),0,encGru0W,encGru0R,encGru0B);
    grouped(states_[0].data(),embedding_.data(),16,16,32,encLinear2);
}
void Dfn::decodeErb(ErbBands& mask) noexcept {
    Hidden input;
    grouped(embedding_.data(),input.data(),16,32,16,erbLinear0);
    gru(input.data(),1,erbGru0W,erbGru0R,erbGru0B);
    gru(states_[1].data(),2,erbGru1W,erbGru1R,erbGru1B);
    auto* a=workA_.data(); auto* b=workB_.data();
    grouped(states_[2].data(),a,16,16,32,erbLinear1);
    addSkip(a,e3_.data(),8,w_+erbConv0,w_+erbConv0Bias);
    conv<1>(a,b,8,erbConv1,erbConv2,erbConv2Bias);
    addSkip(b,e2_.data(),8,w_+erbConv3,w_+erbConv3Bias);
    conv<-2>(b,a,8,erbConv4,erbConv5,erbConv5Bias);
    addSkip(a,e1_.data(),16,w_+erbConv6,w_+erbConv6Bias);
    conv<-2>(a,b,16,erbConv7,erbConv8,erbConv8Bias);
    addSkip(b,e0_.data(),32,w_+erbConv9,w_+erbConv9Bias);
    for(int f=0;f<32;++f) {
        float v=w_[erbConv10Bias];
        for(int k=0;k<3;++k) {
            int pos=f+k-1;
            if(pos<0 || pos>=32) continue;
            for(int j=0;j<64;++j) v+=w_[erbConv10+k*64+j]*b[pos*64+j];
        }
        mask[f]=sigmoid(v);
    }
}
void Dfn::decodeFilter(float* taps) noexcept {
    Hidden input;
    grouped(embedding_.data(),input.data(),8,64,32,dfLinear0);
    gru(input.data(),3,dfGru0W,dfGru0R,dfGru0B);
    gru(states_[3].data(),4,dfGru1W,dfGru1R,dfGru1B);
    grouped(embedding_.data(),input.data(),16,32,16,dfLinear1,false);
    for(int i=0;i<256;++i) input[i]+=states_[4][i];
    grouped(input.data(),taps,16,16,60,dfLinear2,false);
    for(int f=0;f<96;++f) {
        float accum[10]{};
        for(int t=0;t<5;++t) {
            const float* past=c0_[(frame_+1+t)%5].data()+f*64;
            for(int k=0;k<10;++k) {
                const auto* w=w_+dfConv0+(t*10+k)*32;
                const auto* block=past+(k/5)*32;
                float v=0;
                for(int j=0;j<32;++j) v+=block[j]*w[j];
                accum[k]+=v;
            }
        }
        float project[10];
        std::copy_n(w_+dfConv1Bias,10,project);
        gemv_(accum,w_+dfConv1,project,10,10);
        for(int k=0;k<10;++k)
            taps[f*10+k]=std::tanh(taps[f*10+k])+relu(project[k]);
    }
}
bool Dfn::infer(const ErbBands& erb,const Features& spec,Output& out) noexcept {
    if(!beginFrame(erb,spec)) return false;
    decodeErb(out.mask);
    return finishFrame(out);
}
bool Dfn::beginFrame(const ErbBands& erb,const Features& spec) noexcept {
    if(!w_) return false;
    erbs_[0]=erbs_[1]; erbs_[1]=erbs_[2]; erbs_[2]=erb;
    fft_[0]=fft_[1]; fft_[1]=fft_[2]; fft_[2]=spec;
    encode();
    return true;
}
bool Dfn::finishFrame(Output& out) noexcept {
    decodeFilter(out.filter.data());
    float pred=w_[snrB];
    for(int i=0;i<512;++i) pred+=embedding_[i]*w_[snrW+i];
    out.localSnr=sigmoid(pred)*50-15;
    frame_=(frame_+1)%5;
    bool ok=std::isfinite(out.localSnr);
    for(float a:out.mask) ok=ok && std::isfinite(a);
    for(float a:out.filter) ok=ok && std::isfinite(a);
    if(!ok) reset();
    return ok;
}
} // namespace nv
