#include "Test.h"
#include "Analysis/Scope.h"
#include "DSP/Engine.h"
#include <algorithm>
#include <cmath>
#include <memory>
#include <numbers>
#include <random>

using namespace nv;
int main() {
    constexpr int sr=48000;
    auto p=std::make_unique<Monitor>();
    Scope scope;
    DisplayOptions options;
    options.smoothing=0;
    scope.configure(sr,options);
    scope.beginCapture(defaultEdges);
    auto push=[&](int seconds,bool pause) {
        for(int i=0;i<sr*seconds;++i) {
            float a=.4f*float(std::sin(i*2*std::numbers::pi*750/sr));
            p->push({a,a*.5f});
            if(i%1024==0) scope.drain(*p,pause);
        }
        scope.drain(*p,pause);
    };
    push(1,false);
    REQUIRE(scope.status()==Scope::Capture::Recording);
    REQUIRE(std::abs(scope.progress()-.25f)<.00001);
    int count=scope.count();
    REQUIRE(count>=28 && count<=30);
    auto peak=[&](int i) { auto& a=scope.curve(i); return *std::max_element(a.begin(),a.end()); };
    REQUIRE(std::abs(peak(0)+7.9588f)<.01f);
    REQUIRE(std::abs(peak(1)+13.9794f)<.01f);
    REQUIRE(std::abs(peak(2)-peak(1))<.01f);
    push(3,true);
    REQUIRE(count==scope.count() && scope.status()==Scope::Capture::Ready);
    REQUIRE(scope.report().enough);
    for(int i=0;i<4;++i) {
        options.resolution=i; options.history=i; options.zoom=i%3;
        scope.configure(sr,options);
        REQUIRE(scope.size()==(1024<<i));
        push(1,false);
        REQUIRE(std::abs(scope.logPosition(scope.frequency(.61f))-.61f)<1.e-5f);
        REQUIRE(scope.seconds()==(3<<i));
    }
    push(25,false);
    REQUIRE(scope.count()==Scope::historyMax);
    const auto& c=scope.column(0);
    REQUIRE(*std::max_element(c[0].begin(),c[0].end())>220);
    for(int i=0;i<70000;++i) p->push({0,0});
    REQUIRE(p->drops.load()>0 && p->available()<65536);
    p->discard();
    std::vector<float> x(sr*4,0);
    auto silent=assess(x,sr,defaultEdges);
    REQUIRE(!silent.enough && !silent.hasAdvice());
    Settings base;
    REQUIRE(silent.apply(base)==base);
    std::mt19937 rng(8076);
    for(auto& v:x) v=std::normal_distribution<float>(0,.02f)(rng);
    auto noise=assess(x,sr,defaultEdges);
    REQUIRE(noise.suggested[Denoise]>20 && noise.enough && noise.noiseDb>-38);
    for(int i=0;i<int(x.size());++i) x[i]+=.043f*float(std::sin(2*std::numbers::pi*60.25*i/sr));
    x[1900]=x[4201]=.9f;
    std::fill_n(x.data()+4800,10,.9f);
    std::fill_n(x.data()+12000,10,.9f);
    auto r=assess(x,sr,defaultEdges);
    std::printf("Auto hum %.3f Hz, %d impulses, %d clip events, noise %.1f dBFS.\n",
                r.humHz,r.clicks,r.clips,noise.noiseDb);
    REQUIRE(std::abs(r.humHz-60.25f)<.2f && r.suggested[DeHum]>0);
    REQUIRE(r.suggested[DeClip]>0 && r.suggested[DeClick]>0);
    auto changed=r.apply(base);
    REQUIRE(!base.active(DeHum) && changed.active(DeHum));
    REQUIRE(changed.order()==base.order() && changed.quality()==base.quality());
    // An ordinary mono downmix would report silence on the first input
    // and underestimate right-only power by 3.01 dB on the second.
    auto engine=std::make_unique<Engine>();
    auto& meter=engine->meters.monitor;
    meter.enabled=true;
    Settings dry;
    dry.set(MasterMix,0);
    dry.set(Trim,-6.0206f);
    options.resolution=1;
    scope.configure(sr,options);
    auto stereo=[&](float hz,float l,float r) {
        engine->prepare(sr,2,Quality::Live);
        scope.beginCapture(defaultEdges);
        for(int i=0;i<sr*4+engine->latency();i+=256) {
            float a[256],b[256];
            for(int j=0;j<256;++j) {
                const float y=.4f*float(std::sin((i+j)*2*std::numbers::pi*hz/sr));
                a[j]=l*y; b[j]=r*y;
            }
            float* io[]={a,b};
            engine->process(io,io,256,dry);
            scope.drain(meter,false);
        }
        REQUIRE(scope.status()==Scope::Capture::Ready && !scope.interrupted());
    };
    stereo(750,1,-1);
    std::printf("Opposite phase. Input %.3f dBFS, output %.3f, residual %.3f, enough=%d.\n",
        peak(0),peak(1),peak(2),scope.report().enough);
    for(double rate:{44100.,48000.,88200.,96000.}) {
        std::vector<float> hum(size_t(2*rate));
        for(size_t i=0;i<hum.size();++i) hum[i]=.08f*float(std::sin(2*std::numbers::pi*60*i/rate));
        const Report mains=assess(hum,rate,defaultEdges);
        std::printf("Clean mains %.0f Hz. %d plateaus, hum %.2f Hz.\n",rate,mains.clips,mains.humHz);
        REQUIRE(!mains.clips && !mains.suggested[DeClip] && mains.suggested[DeHum]>0);
    }
    REQUIRE(scope.report().enough);
    REQUIRE(std::abs(peak(0)+7.9588f)<.01f);
    REQUIRE(std::abs(peak(1)+13.9794f)<.01f);
    REQUIRE(std::abs(peak(2)-peak(1))<.01f);
    stereo(750,0,1);
    REQUIRE(std::abs(peak(0)+10.9691f)<.01f);
    REQUIRE(std::abs(peak(1)+16.9897f)<.01f);
    REQUIRE(std::abs(peak(2)-peak(1))<.01f);
    stereo(60.25f,1,-1);
    REQUIRE(std::abs(scope.report().humHz-60.25f)<.2f && scope.report().suggested[DeHum]>0);
    REQUIRE(scope.report().clips==0);
    stereo(60.25f,0,1);
    REQUIRE(std::abs(scope.report().humHz-60.25f)<.2f && scope.report().suggested[DeHum]>0);
    scope.beginCapture(defaultEdges);
    for(int i=0;i<70000;++i) meter.push({.001f,.002f});
    scope.drain(meter,true);
    REQUIRE(scope.interrupted() && scope.status()==Scope::Capture::Recording);
    scope.configure(96000,options);
    REQUIRE(!scope.interrupted() && scope.status()==Scope::Capture::Idle && scope.count()==0);
    REQUIRE(scope.progress()==0);
    const auto both=assessStereo(x,x,sr,defaultEdges);
    REQUIRE(both.clips==r.clips && both.clicks==r.clicks && both.confidence==r.confidence);
    REQUIRE(!assessStereo(x,std::span<const float>(x).first(10),sr,defaultEdges).enough);
    std::vector<float> other=x;
    for(int i=0;i<int(other.size());++i) other[i]=.02f*float(std::sin(2*std::numbers::pi*50*i/sr));
    const auto conflict=assessStereo(x,other,sr,defaultEdges);
    REQUIRE(conflict.enough && conflict.confidence<=.5f && conflict.suggested[DeHum]>0);
    REQUIRE(conflict.clips==r.clips && conflict.clicks==r.clicks);
    std::puts("Synchronized stereo FFT/display history, pause, overflow and explicit preview passed.");
}
