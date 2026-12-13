#include "DSP/Transform.h"
#include <algorithm>
#include <numbers>
#include <stdexcept>

namespace nv {
bool Transform::supported(int n) noexcept {
    if (n<2 || n>65536 || n%2) return false;
    for (int r : {2,3,5,7}) while (n%r==0) n/=r;
    return n==1;
}
void Transform::prepare(int length) {
    if (!supported(length)) throw std::invalid_argument("Unsupported transform length");
    length_=length;
    data_.resize(length);
    twiddle_.resize(length);
    permute_.resize(length);
    stages_.clear();
    int n=length, span=1;
    auto root=[](int k, int count) {
        double angle=-2.0*std::numbers::pi*k/count;
        return Complex(float(std::cos(angle)),float(std::sin(angle)));
    };
    for (int r : {2,3,5,7}) while(n%r==0) {
        span*=r;
        Stage step{r,span};
        for(int p=0;p<r;++p) for(int j=0;j<r;++j) step.roots[j*r+p]=root(j*p,r);
        stages_.push_back(step);
        n/=r;
    }
    for (int i=0;i<length;++i) {
        twiddle_[i]=root(i,length);
        int t=i, rev=0;
        for (auto& s : stages_) {
            rev=rev*s.radix + t%s.radix;
            t/=s.radix;
        }
        permute_[i]=rev;
    }
}
template<int R> void Transform::stage(const Stage& s) noexcept {
    const int m=s.size/R, spacing=length_/s.size;
    for (int base=0; base<length_; base+=s.size) {
        Complex* block=data_.data()+base;
        for (int k=0;k<m;++k) {
            if constexpr (R==2) {
                const auto a=block[k], b=block[k+m]*twiddle_[k*spacing];
                block[k]=a+b;
                block[k+m]=a-b;
            } else {
                Complex v[R];
                v[0]=block[k];
                for(int p=1;p<R;++p) v[p]=block[k+p*m]*twiddle_[p*k*spacing];
                for(int j=0;j<R;++j) {
                    Complex y=v[0];
                    for(int p=1;p<R;++p) y+=v[p]*s.roots[j*R+p];
                    block[k+j*m]=y;
                }
            }
        }
    }
}
void Transform::run() noexcept {
    for(const auto& step:stages_) {
        switch(step.radix) {
            case 2: stage<2>(step); break;
            case 3: stage<3>(step); break;
            case 5: stage<5>(step); break;
            case 7: stage<7>(step); break;
        }
    }
}
void Transform::forward(const float* in, Complex* out, const float* window) noexcept {
    for(int i=0;i<length_;++i) {
        int j=permute_[i];
        data_[i]=Complex(window ? in[j]*window[j] : in[j],0.f);
    }
    run();
    std::copy_n(data_.data(),bins(),out);
}
void Transform::inverse(const Complex* in,float* out) noexcept {
    for(int i=0;i<length_;++i) {
        int j=permute_[i];
        data_[i] = j<bins() ? std::conj(in[j]) : in[length_-j];
    }
    run();
    const float scale=1.f/length_;
    for(int i=0;i<length_;++i) out[i]=data_[i].real()*scale;
}
} // namespace nv
