#include "DSP/Transform.h"
#include <algorithm>
#include <numbers>
#include <stdexcept>

namespace nv {
namespace {
Complex root(int k,int count) {
    double angle=-2.0*std::numbers::pi*k/count;
    return {float(std::cos(angle)),float(std::sin(angle))};
}
// Input samples are finite and bounded by Engine. Use the ordinary complex
// product here without changing IEEE validation for any other translation unit.
inline Complex product(Complex a,Complex b) noexcept {
    return {a.real()*b.real()-a.imag()*b.imag(),a.imag()*b.real()+a.real()*b.imag()};
}
}
bool Transform::supported(int n) noexcept {
    if(n<2 || n>65536 || n%2) return false;
    for(int r:{2,3,5,7}) while(n%r==0) n/=r;
    return n==1;
}
void Transform::prepare(int length) {
    if(!supported(length)) throw std::invalid_argument("Unsupported transform length");
    length_=length;
    const int half=length/2;
    data_.resize(half);
    twiddle_.resize(length);
    permute_.resize(half);
    stages_.clear();
    int n=half,span=1;
    for(int r:{2,3,5,7}) while(n%r==0) {
        span*=r;
        Stage step{r,span};
        for(int p=0;p<r;++p) for(int j=0;j<r;++j) step.roots[j*r+p]=root(j*p,r);
        stages_.push_back(step);
        n/=r;
    }
    for(int i=0;i<half;++i) {
        twiddle_[i]=root(i,half);
        twiddle_[i+half]=product({0,-1},root(i,length));
        int t=i,rev=0;
        for(const auto& step:stages_) {
            rev=rev*step.radix+t%step.radix;
            t/=step.radix;
        }
        permute_[i]=rev;
    }
}
template<int R> void Transform::stage(const Stage& s) noexcept {
    const int m=s.size/R,half=length_/2,spacing=half/s.size;
    for(int base=0;base<half;base+=s.size) {
        Complex* block=data_.data()+base;
        for(int k=0;k<m;++k) {
            if constexpr(R==2) {
                const auto a=block[k],b=product(block[k+m],twiddle_[k*spacing]);
                block[k]=a+b;
                block[k+m]=a-b;
            } else {
                // In odd-radix butterflies conjugate root pairs share the
                // cosine term, and use opposite signs on the sine term.
                constexpr int pairs=(R-1)/2;
                Complex plus[pairs],minus[pairs];
                const auto center=block[k];
                auto dc=center;
                for(int p=1;p<=pairs;++p) {
                    const auto a=product(block[k+p*m],twiddle_[p*k*spacing]);
                    const auto b=product(block[k+(R-p)*m],twiddle_[(R-p)*k*spacing]);
                    plus[p-1]=a+b;
                    minus[p-1]={b.imag()-a.imag(),a.real()-b.real()};
                    dc+=plus[p-1];
                }
                block[k]=dc;
                for(int j=1;j<=pairs;++j) {
                    auto real=center;
                    Complex imag{};
                    for(int p=1;p<=pairs;++p) {
                        auto weight=s.roots[j*R+p];
                        real+=plus[p-1]*weight.real();
                        imag+=minus[p-1]*weight.imag();
                    }
                    block[k+j*m]=real+imag;
                    block[k+(R-j)*m]=real-imag;
                }
            }
        }
    }
}
void Transform::run() noexcept {
    for(const auto& step:stages_) {
        switch(step.radix) {
            case 2:stage<2>(step);break;
            case 3:stage<3>(step);break;
            case 5:stage<5>(step);break;
            case 7:stage<7>(step);break;
        }
    }
}
// Pack the even and odd real samples into one complex transform of size N/2.
// Unpack the paired bins using the Hermitian symmetry of each real sequence.
void Transform::forward(const float* in,Complex* out,const float* window) noexcept {
    const int half=length_/2;
    for(int i=0;i<half;++i) {
        int j=permute_[i]*2;
        data_[i]=window?Complex(in[j]*window[j],in[j+1]*window[j+1]):Complex(in[j],in[j+1]);
    }
    run();
    out[0]={data_[0].real()+data_[0].imag(),0};
    out[half]={data_[0].real()-data_[0].imag(),0};
    for(int i=1;i<=half/2;++i) {
        const auto a=data_[i],b=std::conj(data_[half-i]);
        auto sum=(a+b)*.5f,offset=product(a-b,twiddle_[half+i])*.5f;
        out[i]=sum+offset;
        out[half-i]=std::conj(sum-offset);
    }
}
void Transform::inverse(const Complex* in,float* out) noexcept {
    const int half=length_/2;
    data_[0]={in[0].real()+in[half].real(),in[half].real()-in[0].real()};
    for(int i=1;i<half;++i) {
        const int k=permute_[i];
        const auto a=std::conj(in[k]),b=in[half-k];
        data_[i]=a+b+product(a-b,twiddle_[half+k]);
    }
    run();
    const float scale=1.f/length_;
    for(int i=0;i<half;++i) {
        out[i*2]=data_[i].real()*scale;
        out[i*2+1]=-data_[i].imag()*scale;
    }
}
} // namespace nv
