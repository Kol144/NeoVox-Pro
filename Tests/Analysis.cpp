#include "Test.h"
#include "Analysis/Scope.h"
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
    std::puts("Synchronized FFT/display history, pause, overflow and explicit preview passed.");
}
