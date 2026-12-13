#include "Neural/FastMask.h"
#include "FastWeights.h"

namespace nv {
namespace {
template<int N> float localAverage(const Curve& v,int f,int count) noexcept {
    float x=0;
    for(int k=-N;k<=N;++k) x+=v[std::clamp(k+f,0,count-1)];
    return x/(2*N+1);
}
inline float logp(float p) noexcept { return 10*std::log10(1.e-13f+p); }
float estimate(const float (&x)[16]) noexcept {
    using namespace fastweights;
    alignas(32) float h[24],v[12];
    std::copy_n(b1,24,h);
    std::copy_n(b2,12,v);
    for(int i=0;i<16;++i) {
        const float u=std::clamp(x[i],-4.f,4.f);
        for(int j=0;j<24;++j) h[j]+=w1[i*24+j]*u;
    }
    for(int i=0;i<24;++i) {
        float a=std::max(0.f,h[i]);
        for(int j=0;j<12;++j) v[j]+=w2[i*12+j]*a;
    }
    float y=b3[0];
    for(int i=0;i<12;++i) y+=std::max(0.f,v[i])*w3[i];
    return 1/(1+std::exp(std::clamp(-y,-50.f,50.f)));
}
}
void FastMask::prepare(const Geometry& g) noexcept {
    for(int i=0;i<g.bins();++i) pitch_[i]=std::log2(1+i*g.binHz()/120)*.25f-1;
    reset();
}
float FastMask::infer(const Spectrum& in,const Geometry& g,Spectrum& gains) noexcept {
    const int count=std::min(g.bins(),1+int(24000/g.binHz()));
    const int low=std::min(count,int(3800/g.binHz())+1);
    const int high=std::min(count,int(5200/g.binHz())+1);
    const float norm=1.f/(g.length*g.length);
    float total=0,mid=0,bright=0,mean=0,peak=-150;
    const float a=1-std::exp(-g.hopMs()/80), b=1-std::exp(-g.hopMs()/100);
    for(int i=0;i<count;++i) {
        const float p=power_[i]=std::norm(in[i])*norm;
        const float d=level_[i]=logp(p);
        if(first_) { delta_[i]=0; slow_[i]=floor_[i]=previous_[i]=d; }
        delta_[i]+=b*(std::abs(d-slow_[i])-delta_[i]);
        slow_[i]+=a*(d-slow_[i]);
        floor_[i]=std::min(slow_[i],floor_[i]+.0065f*g.hopMs());
        peak=std::max(peak,d); mean+=d; total+=p;
        if(i<low) mid+=p;
        if(i>=high) bright+=p;
    }
    first_=false;
    mean/=count;
    const float avg=logp(total/count);
    mid=logp(mid/low);
    bright=count>high ? logp(bright/(count-high)) : avg;
    float kept=0;
    for(int i=0;i<count;++i) {
        const float d=level_[i],narrow=localAverage<2>(level_,i,count);
        const float x[16]={(d+76)/33,(avg+73)/35,(d-avg)/18,(d-narrow)/10,
            (narrow-localAverage<8>(level_,i,count))/12,(d-slow_[i])/12,
            (slow_[i]-floor_[i])/22,(d-floor_[i])/16,(peak-d)/32,(avg-mean)/20,
            (mid-bright)/22,delta_[i]/10,pitch_[i],(slow_[i]-localAverage<3>(slow_,i,count))/9,
            (mid-avg)/6,(d-previous_[i])/14};
        const float mask=estimate(x);
        previous_[i]=d;
        gains[i]=Complex(mask,0);
        kept+=mask*mask*power_[i];
    }
    for(int i=count;i<g.bins();++i) gains[i]=gains[count-1];
    return bound(kept/(total+1.e-12f));
}
} // namespace nv
