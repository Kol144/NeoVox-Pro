#include "Test.h"
#include "DSP/Engine.h"
#include "Neural/Model.h"
#include "Presets/Factory.h"
#include <array>
#include <cstdlib>
#include <cmath>
#include <limits>
#include <memory>
#include <new>
#include <numbers>
#include <random>
#ifdef _WIN32
#include <malloc.h>
#endif

namespace {
thread_local bool watching=false;
thread_local unsigned allocations=0,deallocations=0;
void* allocate(std::size_t n,std::size_t align=0) {
    allocations+=watching;
    n=std::max<std::size_t>(n,1);
    void* p=nullptr;
    if(!align) p=std::malloc(n);
#ifdef _WIN32
    else p=_aligned_malloc(n,align);
#else
    else if(posix_memalign(&p,align,n)) p=nullptr;
#endif
    if(!p) throw std::bad_alloc();
    return p;
}
void release(void* p,bool aligned=false) noexcept {
    deallocations+=watching;
#ifdef _WIN32
    if(aligned) { _aligned_free(p);return; }
#else
    (void)aligned;
#endif
    std::free(p);
}
}
void* operator new(std::size_t n) {return allocate(n);}
void* operator new[](std::size_t n) {return allocate(n);}
void* operator new(std::size_t n,std::align_val_t a) {return allocate(n,std::size_t(a));}
void* operator new[](std::size_t n,std::align_val_t a) {return allocate(n,std::size_t(a));}
void operator delete(void* p) noexcept {release(p);}
void operator delete[](void* p) noexcept {release(p);}
void operator delete(void* p,std::size_t) noexcept {release(p);}
void operator delete[](void* p,std::size_t) noexcept {release(p);}
void operator delete(void* p,std::align_val_t) noexcept {release(p,true);}
void operator delete[](void* p,std::align_val_t) noexcept {release(p,true);}
void operator delete(void* p,std::size_t,std::align_val_t) noexcept {release(p,true);}
void operator delete[](void* p,std::size_t,std::align_val_t) noexcept {release(p,true);}

namespace {
using namespace nv;
void transitions(Engine& e) {
    constexpr int n=48000;
    auto wave=[](int i) {return .19f*float(std::sin(i*(232.*2*std::numbers::pi/n)));};
    std::array<float,256> left,right;
    float* buffer[]={left.data(),right.data()};
    float worst=0,maxDryError=0;
    for(int q=0;q<4;++q) for(int trigger=0;trigger<5;++trigger) {
        Settings s;
        s.set(Profile,float(q));
        e.prepare(n,2,s.quality());
        int offset=0;
        uint32_t asleep=0;
        float previous=0;
        for(int pass=0;pass<140;++pass) {
            float off=pass>=25 && pass<101;
            if(trigger==0) s.set(MasterBypass,off);
            if(trigger==1) s.set(MasterMix,(1-off)*100);
            if(trigger==2) s.set(Denoise,Enabled,1-off);
            if(trigger==3) s.set(Denoise,Bypass,off);
            if(trigger==4) for(int k=0;k<6;++k) s.set(BandEnabled+k,1-off);
            for(int j=0;j<256;++j) left[j]=right[j]=wave(offset+j);
            watching=true;
            e.process(buffer,buffer,256,s);
            watching=false;
            uint32_t calls=e.meters.neuralFrames.load();
            if(pass==24) REQUIRE(calls>0);
            if(pass==50) asleep=calls;
            if(pass>=51 && pass<=100) REQUIRE(calls==asleep);
            if(pass==139) REQUIRE(calls>asleep);
            for(float v:left) {
                REQUIRE(std::isfinite(v) && std::abs(v)<.5f);
                if(pass>=53 && pass<101)
                    maxDryError=std::max(maxDryError,std::abs(v-wave(offset-e.latency())));
                worst=std::max(worst,std::abs(v-previous));
                previous=v;
                ++offset;
            }
        }
        REQUIRE(e.meters.faults==0);
    }
    std::printf("20 suspend/resume cases. Largest sample step %.7f. Aligned dry residual %.9f.\n",worst,maxDryError);
    REQUIRE(maxDryError<1.e-6f);
    REQUIRE(worst<.021f);
}
void coldStart(Engine& e) {
    // When waking mid-stream DFN's first two centre frames do not yet
    // exist. The delayed dry signal must cover those hops in both channels.
    float worst=0;
    for(auto profile:{Quality::Balanced,Quality::Ultra}) for(auto m:{Denoise,Isolation}) {
        Settings s;
        s.set(Profile,float(profile));
        s.set(Denoise,Enabled,0);
        s.set(m,Amount,100);
        e.prepare(48000,2,profile);
        constexpr int h=480;
        std::array<float,h> l,r;
        float* audio[]={l.data(),r.data()};
        auto wave=[](int i) {return .23f*float(std::sin(i*(188.*2*std::numbers::pi/48000)));};
        for(int pass=0;pass<14;++pass) {
            if(pass==9) s.set(m,Enabled,1);
            for(int i=0;i<h;++i) l[i]=r[i]=wave(pass*h+i);
            watching=true;
            e.process(audio,audio,h,s);
            watching=false;
            if(pass<9 || pass>11) continue;
            for(int i=0;i<h;++i) for(auto* ch:audio)
                worst=std::max(worst,std::abs(ch[i]-wave(pass*h+i-e.latency())));
        }
    }
    std::printf("Maximum error before neural lookahead available %.8f.\n",worst);
    REQUIRE(worst<2.e-6f);
}
void inferenceSharing(Engine& e) {
    // DeBleed can use a correlated auxiliary feed instead of the neural
    // prior. Running three clients together must still advance one model.
    std::array<float,256> x{},dst{},ref{};
    const float* src[]={x.data()};
    float* out[]={dst.data()};
    for(int q=0;q<4;++q) {
        uint32_t expected=0;
        for(int route=0;route<6;++route) {
            Settings s;
            s.set(Profile,float(q));
            s.set(Denoise,Enabled,route==0 || route==1);
            s.set(Isolation,Enabled,route==1);
            s.set(DeBleed,Enabled,route!=0);
            s.set(DeBleed,Bypass,route==5);
            e.prepare(48000,1,s.quality());
            for(int block=0;block<40;++block) {
                for(int i=0;i<256;++i) {
                    const double t=(block*256+i)*(2*std::numbers::pi/48000);
                    x[i]=float(.1*std::sin(190*t));
                    ref[i]=float(.04*std::sin(355*t));
                }
                watching=true;
                e.process<float>(src,out,256,s,route==3?ref.data():nullptr,route==4?ref.data():nullptr);
                watching=false;
                for(float a:dst) REQUIRE(std::isfinite(a));
            }
            const auto passes=e.meters.neuralFrames.load();
            if(route==0) expected=passes;
            const bool neural=route<2 || (route==2 && e.geometry().deep());
            REQUIRE(expected>0 && passes==(neural?expected:0));
        }
    }
    std::puts("24 neural routing cases, shared inference and auxiliary bypass verified.");
}
void randomBlocks(Engine& e,int rounds) {
    std::mt19937 rng(173104);
    std::uniform_real_distribution<float> noise(-.1f,.1f);
    constexpr int sizes[]={1,7,32,63,64,127,128,173,256,387,480,512,1024,1139};
    constexpr int rates[]={44100,48000,88200,96000};
    std::array<float,1139> l,r,reference;
    float* channels[]={l.data(),r.data()};
    std::size_t total=0;
    double seconds=0;
    float largest=0;
    for(int run=0;run<rounds;++run) {
        int n=(run/4)%4,sr=rates[n],ch=1+(run/16)%2;
        auto settings=factory().back().sound;
        settings.set(Profile,float(run%4));
        e.prepare(sr,ch,settings.quality());
        e.meters.monitor.enabled=run%2;
        REQUIRE(e.storageBytes()>sizeof(e) && e.storageBytes()==e.meters.engineBytes);
        for(int i=0;i<122;++i) {
            int length=sizes[rng()%std::size(sizes)];
            if(i%11==0) settings.set(Order,float(rng()%permutations));
            if(i%3==0) {
                const Module m=Module(rng()%moduleCount);
                settings.set(m,Amount,float(rng()%101));
                settings.set(m,Wet,float(rng()%101));
            }
            if(i%17==0) settings.set(MasterBypass,float(rng()%2));
            if(i%19==0) settings.set(Crossovers+int(rng()%5),float(rng()%22000));
            if(i==32) settings.set(BandSolo+int(rng()%6),1);
            if(i==90) e.reset();
            for(int j=0;j<length;++j) {
                reference[j]=noise(rng);
                l[j]=noise(rng)+reference[j]*.35f;
                r[j]=noise(rng)-reference[j]*.29f;
            }
            if(i%16==3) l[0]=std::numeric_limits<float>::infinity();
            if(i%13==6) r[0]=std::numeric_limits<float>::quiet_NaN();
            if(i%20==1) l[0]=std::numeric_limits<float>::denorm_min();
            const float* ref=i%20<12?reference.data():nullptr;
            watching=true;
            e.process(channels,channels,length,settings,ref);
            watching=false;
            for(int c=0;c<ch;++c) for(int j=0;j<length;++j) {
                REQUIRE(std::isfinite(channels[c][j]));
                largest=std::max(largest,std::abs(channels[c][j]));
            }
            REQUIRE(e.meters.block==length && std::isfinite(e.meters.load.load()));
            REQUIRE(e.meters.faults==0 && e.meters.modelOk);
            total+=length;
            seconds+=double(length)/sr;
        }
        e.meters.monitor.discard();
    }
    std::printf("%d variable blocks, %zu samples, %.2f audio seconds, peak %.6f. C++ new/delete %u/%u.\n",
        rounds*122,total,seconds,largest,allocations,deallocations);
    REQUIRE(largest<4.f);
}
}
int main(int argc,char** argv) {
    auto engine=std::make_unique<Engine>();
    REQUIRE(modelData() && modelBytes()==8537632);
    transitions(*engine);
    coldStart(*engine);
    inferenceSharing(*engine);
    int rounds=argc==2?std::clamp(std::atoi(argv[1]),32,100000):32;
    randomBlocks(*engine,rounds);
    REQUIRE(!allocations && !deallocations);
}
