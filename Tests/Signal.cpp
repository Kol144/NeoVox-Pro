#include "Test.h"
#include "DSP/Engine.h"
#include <algorithm>
#include <cmath>
#include <memory>
#include <numbers>
#include <random>
#include <vector>

using namespace nv;
namespace {
constexpr int rate=48000;
using Wave=std::vector<float>;
Wave generate(int n) {
    Wave x(n);
    std::mt19937 rng(254);
    for(int i=0;i<n;++i) {
        double t=double(i)/rate;
        x[i]=float(.29*std::sin(315*t)+.21*std::sin(1700*t)+.012*std::sin(24317*t)
                   +std::uniform_real_distribution<float>(-.032f,.032f)(rng));
        x[i]=std::clamp(x[i],-.34f,.34f);
        if(i%3289==700) x[i]=.88f;
        if(i>n*.35f && i<n*.65f) x[i]=std::uniform_real_distribution<float>(-.015f,.015f)(rng);
    }
    // Breath-like burst with a low-pass spectral tilt. Broadband hiss at
    // Nyquist is deliberately rejected by the sibilance guard.
    for(int i=int(n*.65f)-1;i>int(n*.35f)+7;--i) {
        float v=0;
        for(int j=0;j<7;++j) v+=x[i-j];
        x[i]=v*.4f;
    }
    return x;
}
Wave render(Engine& engine,const Wave& x,const Settings& s,int block=173,bool monitor=false,int sampleRate=rate) {
    engine.prepare(sampleRate,1,s.quality());
    engine.meters.monitor.enabled=monitor;
    engine.meters.monitor.discard();
    const int delay=engine.latency();
    Wave src=x,dst(x.size()+delay);
    src.resize(dst.size());
    for(int i=0;i<int(src.size());i+=block) {
        const float* in=src.data()+i;
        float* out=dst.data()+i;
        engine.process(&in,&out,std::min(block,int(src.size())-i),s);
    }
    dst.erase(dst.begin(),dst.begin()+delay);
    return dst;
}
float distance(const Wave& a,const Wave& b) {
    REQUIRE(a.size()==b.size());
    float result=0;
    for(size_t i=0;i<a.size();++i) {
        REQUIRE(std::isfinite(a[i]) && std::isfinite(b[i]));
        result=std::max(result,std::abs(a[i]-b[i]));
    }
    return result;
}
void bands(Engine& e) {
    const auto x=generate(19734);
    for(int q=0;q<4;++q) for(int sr:{44100,48000,88200,96000}) {
        Settings s;
        s.set(Profile,float(q));
        s.set(Denoise,Enabled,0);
        s.set(Crossovers,155); s.set(Crossovers+1,430);
        s.set(Crossovers+2,880); s.set(Crossovers+3,2701); s.set(Crossovers+4,7111);
        Wave sum(x.size(),0);
        for(int i=0;i<6;++i) {
            s.set(BandSolo+i,1);
            auto band=render(e,x,s,129,false,sr);
            s.set(BandSolo+i,0);
            for(size_t j=0;j<x.size();++j) sum[j]+=band[j];
        }
        REQUIRE(distance(sum,x)<2e-6f);
        for(int i=0;i<6;++i) s.set(BandEnabled+i,0);
        s.set(Denoise,Enabled,1);
        REQUIRE(distance(x,render(e,x,s,308,false,sr))<1e-6f);
        for(int i=0;i<5;++i) s.set(Crossovers+i,22000.f-1000*i);
        const auto edges=s.edges(sr);
        REQUIRE(edges[4]<sr*.5f);
        for(int i=1;i<5;++i) REQUIRE(edges[i]>edges[i-1]);
    }
    // A selected tone leaves the chosen band when the crossover is moved.
    auto tone=x;
    for(size_t i=0;i<x.size();++i) tone[i]=float(.5*std::sin(2*std::numbers::pi*750*i/rate));
    Settings s;
    s.set(Denoise,Enabled,0);
    s.set(BandSolo+2,1);
    auto a=render(e,tone,s);
    s.set(Crossovers+2,500);
    auto b=render(e,tone,s);
    double ea=0,eb=0;
    for(size_t i=2000;i+2000<a.size();++i) { ea+=a[i]*a[i]; eb+=b[i]*b[i]; }
    REQUIRE(ea>1000*eb);
    std::printf("Band partition verified, tone selectivity %.2f dB.\n",10*std::log10(ea/eb));
}
void mixing(Engine& e) {
    const auto x=generate(38713);
    for(auto m:recommended) {
        Settings s;
        s.set(Denoise,Enabled,0);
        s.set(m,Enabled,1);
        s.set(m,Amount,100);
        if(m==DeHum) s.set(DeHum,Mode,1);
        auto y=render(e,x,s);
        REQUIRE(distance(y,x)>1e-6f);
        const auto z=render(e,x,s,64,true);
        REQUIRE(distance(y,z)<1e-7f);
        s.set(m,Wet,0);
        REQUIRE(distance(x,render(e,x,s))<1e-6);
        s.set(m,Wet,100);
        s.set(m,Bypass,1);
        REQUIRE(distance(x,render(e,x,s))<1e-6);
        s.set(m,Bypass,0);
        s.set(m,Wet,50);
        auto half=render(e,x,s);
        Wave ref(x.size());
        for(size_t i=0;i<x.size();++i) ref[i]=.5f*(y[i]+x[i]);
        std::printf("%-16s dry/wet residual %.8f\n",moduleNames[m].data(),distance(half,ref));
        REQUIRE(distance(half,ref)<2e-6f);
        s.set(m,Wet,100);
        s.set(MasterMix,50);
        REQUIRE(distance(render(e,x,s),ref)<2e-6f);
        s.set(MasterMix,0);
        REQUIRE(distance(x,render(e,x,s))<1e-7f);
        s.set(MasterMix,100);
        s.set(MasterBypass,1);
        REQUIRE(distance(x,render(e,x,s))<1e-7f);
    }
    Settings all;
    for(auto m:recommended) all.set(m,Enabled,1);
    auto a=render(e,x,all,7);
    REQUIRE(distance(a,render(e,x,all,1024))<1e-7f);
    all.set(Order,permutations-1);
    REQUIRE(distance(a,render(e,x,all))>1.e-5f);
}
}
int main() {
    auto engine=std::make_unique<Engine>();
    bands(*engine); mixing(*engine);
}
