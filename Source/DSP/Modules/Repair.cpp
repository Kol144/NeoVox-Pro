#include "DSP/Modules/Repair.h"
#include <numbers>

namespace nv {
namespace {
float hermite(float a,float b,float m,float n,float u) noexcept {
    const float v=1-u;
    return a*v*v*(1+2*u)+b*u*u*(1+2*v)+u*v*(m*v-n*u);
}
float localFrequency(float a,float b,float c) noexcept {
    // A sinusoid obeys x[n+1] + x[n-1] = 2 cos(w) x[n].
    if(b<=1e-4f) return 0;
    const float cosw=(a+c)*.5f/b;
    return cosw>0 && cosw<1 ? std::acos(cosw) : 0;
}
}

float ClipRepair::rebuild(float* x,int n,const Geometry& g,const Settings& s) noexcept {
    const bool manual=s.get(DeClip,Mode)>.5f;
    const float ceiling=gain(s.get(DeClip,Threshold));
    const float amount=s.mix(DeClip);
    const int limit=std::max(4,int(g.rate*.005f));
    float high=0;
    for(int i=0;i<n;++i) high=std::max(high,std::abs(x[i]));
    // A small fraction of clipped samples argues against a large
    // overshoot. This bound is relaxed for locally sinusoidal peaks.
    int damaged=0;
    for(int i=0;i<n;++i) damaged+=std::abs(x[i])>=(manual?ceiling:high)*.9998f;
    const float occupancy=float(damaged)/n;
    float restored=0;
    for(int i=3;i<n-3;) {
        const float sign=x[i]>=0?1.f:-1.f;
        const float rail=manual?ceiling:std::abs(x[i]);
        const float tol=std::max(1.6e-5f,rail*2.e-5f);
        if(sign*x[i]<rail-tol || sign*x[i-1]>=rail-tol ||
           (!manual && (rail<.004f || rail<high*.86f || std::abs(x[i+1]-x[i])>tol))) {
            ++i;
            continue;
        }
        int end=i+1;
        if(manual) while(end<n && sign*x[end]>=rail-tol) ++end;
        else while(end<n && std::abs(x[end]-x[i])<=tol) ++end;
        const int run=end-i;
        if(end+2>=n || run>limit || sign*x[end]>=rail-tol) { i=end; continue; }

        const float a=sign*x[i-1],b=sign*x[end],duration=float(run+1);
        const float left=a-sign*x[i-2],right=b-sign*x[end+1];
        if(left<=0 || right<=0) { i=end; continue; }
        const float wa=localFrequency(sign*x[i-3],sign*x[i-2],a);
        const float wb=localFrequency(b,sign*x[end+1],sign*x[end+2]);
        const float omega=(wa+wb)*.5f;
        const float span=omega*duration;
        const bool stationary=std::abs(wa-wb)<.025f*omega+.00002f && span>.02f && span<2.52f;
        const float cap=stationary?3.f:1.f+.085f+1.75f*occupancy*occupancy;
        const float maxPeak=std::min(cap*rail,rail+std::max(left,right)*duration*.53f);
        const float m0=duration*std::min(left,rail*.9f);
        const float m1=-duration*std::min(right,rail*.9f);
        for(int j=0;j<run;++j) {
            const float u=float(j+1)/duration;
            float peak=hermite(a,b,m0,m1,u);
            if(stationary) {
                float sine=(a*std::sin(span*(1-u))+b*std::sin(span*u))/std::sin(span);
                peak=mix(peak,sine,.94f);
            }
            // Bound the *shape*, not just its maximum. A flat cap here would
            // produce another rectangular clipping plateau.
            const float allowed=stationary ? maxPeak : rail+(maxPeak-rail)*4*u*(1-u);
            peak=std::clamp(peak,rail,allowed);
            // Where a lower clip rail leaves headroom, confine limiting to
            // reconstructed values and keep the rest of the waveform unchanged.
            if(rail<.965f && peak>.965f) peak=.965f+.034f*std::tanh((peak-.965f)/.034f);
            // Never reduce the magnitude of an already valid sample above
            // the manual detection ceiling during reconstruction.
            x[i+j]=sign*mix(sign*x[i+j],std::max(sign*x[i+j],peak),amount);
            restored=std::max(restored,std::abs(x[i+j]));
        }
        i=end;
    }
    return restored;
}
void ClipRepair::process(Stereo& x,const Geometry& g,const Settings& s) noexcept {
    float restored=0;
    for(int c=0;c<g.channels;++c)
        restored=std::max(restored,rebuild(x[c].data(),g.length,g,s));
    float target=restored>1 ? .995f/restored : 1.f;
    headroom_=std::min(target,follow(headroom_,target,300,g.hopMs()));
    if(headroom_<.999999f) for(int c=0;c<g.channels;++c)
        for(int i=0;i<g.length;++i) x[c][i]*=headroom_;
}

void ClickRepair::channel(float* x,int n,const Geometry& g,const Settings& s) noexcept {
    const float amount=s.mix(DeClick);
    const float sensitivity=s.get(DeClick,Sensitivity)*.01f;
    const int maxRun=std::max(1,int(s.get(DeClick,Duration)*.001f*g.rate+.5f));
    const int context=std::clamp(int(g.rate*.00055f),5,64);
    const float factor=18.f-14.f*sensitivity;
    // The local first-difference envelope on both sides excludes the event.
    // Two opposing edges and a credible return to the trend are required.
    cumulative_[0]=cumulative_[1]=0;
    for(int i=1;i<n;++i) cumulative_[i+1]=cumulative_[i]+std::abs(x[i]-x[i-1]);
    for(int i=context+2;i<n-context-2;++i) {
        const float jump=x[i]-x[i-1];
        const float left=(cumulative_[i]-cumulative_[i-context])/context;
        const float gate=.0003f+factor*(left+.000025f);
        if(std::abs(jump)<gate) continue;
        int end=-1;
        for(int j=i+1;j<=std::min(i+maxRun,n-context-1);++j) {
            const float edge=x[j]-x[j-1];
            if(edge*jump>=0 || std::abs(edge)<std::abs(jump)*.33f) continue;
            const float right=(cumulative_[j+1+context]-cumulative_[j+1])/context;
            const float diff=std::max(left,right);
            if(std::abs(edge)<factor*right*.74f+.0002f ||
               std::abs(jump)<right*factor*.72f) continue;
            if(std::abs(x[j]-x[i-1])>std::abs(jump)*.42f+2.6f*diff*(j-i)) continue;
            if(std::abs(jump+edge)>1.3f*std::abs(jump)+diff) continue;
            end=j;
            break;
        }
        if(end<0) continue;
        const float span=float(end-i+1);
        const float a=x[i-1],b=x[end];
        const float boundSlope=.75f*std::abs(b-a)+.14f*std::abs(jump);
        const float da=std::clamp((a-x[i-2])*span,-boundSlope,boundSlope);
        const float db=std::clamp((x[end+1]-b)*span,-boundSlope,boundSlope);
        for(int j=i;j<end;++j) {
            float estimate=hermite(a,b,da,db,float(j-i+1)/span);
            x[j]=mix(x[j],estimate,amount);
        }
        i=end;
    }
}
void ClickRepair::process(Stereo& x,const Geometry& g,const Settings& s) noexcept {
    for(int c=0;c<g.channels;++c) channel(x[c].data(),g.length,g,s);
}
} // namespace nv
