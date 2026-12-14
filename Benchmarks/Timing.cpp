#include "DSP/Engine.h"
#include "Neural/Model.h"
#include "Presets/Factory.h"
#include <charconv>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <numbers>
#include <numeric>
#include <random>
#include <string>
#include <string_view>
#include <vector>
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <psapi.h>
#else
#include <unistd.h>
#include <fstream>
#endif

namespace {
using namespace nv;
using Clock=std::chrono::steady_clock;
struct Options {
    bool matrix=false,full=false,display=false;
    int seconds=3,channels=2,instances=1,rate=48000,block=256;
    std::string_view only="all",profile="all";
};
[[noreturn]] void help(int code) {
    std::fprintf(stderr,
        "NeoVox Pro - offline DSP benchmark (CSV on stdout)\n"
        "  --seconds 1..120   --channels 1|2   --instances 1..32\n"
        "  --rate 44100|48000|88200|96000   --block 64..4096\n"
        "  --profile Eco|Balanced|Ultra|Live|all\n"
        "  --case all|idle|bypass|Denoise|DeReverb|Isolation|DeWind|DeHum|DeClick|\n"
        "         DeBreath|DeBleed|DeClip|reference|vocal|chain\n"
        "  --matrix    four rates x five blocks for Denoise and chain\n"
        "  --full      four rates x five blocks for all cases\n"
        "  --display   include audio-side meter and sample queue operations\n"
        "The callback budget is per block for all instances processed in series.\n");
    std::exit(code);
}
Options parse(int argc,char** argv) {
    Options o;
    for(int i=1;i<argc;++i) {
        const std::string_view arg=argv[i];
        if(arg=="--help") help(0);
        if(arg=="--matrix") { o.matrix=true;continue; }
        if(arg=="--full") { o.full=o.matrix=true;continue; }
        if(arg=="--display") { o.display=true;continue; }
        if(++i>=argc) help(2);
        const std::string_view option=argv[i];
        if(arg=="--profile") {o.profile=option;continue;}
        if(arg=="--case") {o.only=option;continue;}
        int v=0;
        auto r=std::from_chars(option.begin(),option.end(),v);
        if(r.ec!=std::errc{} || r.ptr!=option.end()) help(2);
        if(arg=="--seconds" && v>=1 && v<=120) o.seconds=v;
        else if(arg=="--channels" && (v==1||v==2)) o.channels=v;
        else if(arg=="--instances" && v>=1 && v<=32) o.instances=v;
        else if(arg=="--rate" && (v==44100 || v==48000 || v==88200 || v==96000)) o.rate=v;
        else if(arg=="--block" && v>=64 && v<=4096) o.block=v;
        else help(2);
    }
    return o;
}
std::size_t workingSet() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS pm{};
    if(GetProcessMemoryInfo(GetCurrentProcess(),&pm,sizeof(pm))) return pm.WorkingSetSize;
#else
    std::ifstream input("/proc/self/statm");
    std::size_t total=0,resident=0;
    if(input>>total>>resident) return resident*std::size_t(sysconf(_SC_PAGESIZE));
#endif
    return 0;
}
struct Material {
    std::vector<float> left,right,ref;
    explicit Material(int sr,int buffer) {
        std::mt19937 rng(16214);
        std::uniform_real_distribution<float> noise(-.028f,.028f);
        int n=(sr*3/buffer+1)*buffer;
        left.resize(n);right.resize(n);ref.resize(n);
        for(int i=0;i<n;++i) {
            double t=2*std::numbers::pi*i/sr;
            double phase=174*t+1.6*std::sin(5*t);
            float voice=float((.65+.25*std::sin(3*t))*(.21*std::sin(phase)+.12*std::sin(2*phase)
                         +.082*std::sin(5*phase)+.03*std::sin(19*phase)));
            ref[i]=float(.1*std::sin(312*t)+.028*std::sin(632*t))+.55f*noise(rng);
            float base=voice+.027f*float(std::sin(t*60))+.5f*ref[i]+(i%10349==0?.62f:0.f);
            left[i]=std::clamp(base+noise(rng),-.36f,.36f);
            right[i]=std::clamp(.89f*base+noise(rng),-.36f,.36f);
        }
    }
};
constexpr const char* names[]={"DeClip","DeClick","DeHum","DeWind","Denoise","DeReverb","Isolation","DeBleed","DeBreath",
                               "reference","vocal","chain","idle","bypass"};
Settings settings(int profile,int index) {
    Settings s;
    s.set(Denoise,Enabled,0);
    if(index<moduleCount) s.set(Module(index),Enabled,1);
    else if(index==9) s.set(DeBleed,Enabled,1);
    else if(index==10) for(auto m:{Denoise,DeReverb,Isolation}) s.set(m,Enabled,1);
    else if(index==11) s=factory().back().sound;
    else if(index==13) { s.set(Denoise,Enabled,1);s.set(MasterBypass,1); }
    s.set(Profile,float(profile));
    return s;
}
using Engines=std::vector<std::unique_ptr<Engine>>;
void run(Engines& engines,const Options& options,int sr,int block,int profile,int index,const Material& audio) {
    const auto config=settings(profile,index);
    for(auto& e:engines) {
        e->prepare(sr,options.channels,Quality(profile));
        e->meters.monitor.enabled=options.display;
        e->meters.monitor.discard();
    }
    int total=std::max(1,(sr*options.seconds+block-1)/block);
    std::vector<double> times(total);
    std::vector<float> left(block),right(block);
    float* dest[2]={left.data(),right.data()};
    const double budget=block*1.e6/sr;
    int exceeded=0;
    double checksum=0;
    const int warmup=std::max(2,sr/(5*block));
    for(int i=-warmup;i<total;++i) {
        const int offset=(i+warmup)*block%int(audio.left.size());
        const float* src[2]={audio.left.data()+offset,audio.right.data()+offset};
        const float* ref=index==9||index==11?audio.ref.data()+offset:nullptr;
        auto begin=Clock::now();
        for(auto& e:engines) e->process(src,dest,block,config,ref);
        auto end=Clock::now();
        if(options.display) for(auto& e:engines) e->meters.monitor.discard();
        if(i<0) continue;
        times[i]=std::chrono::duration<double,std::micro>(end-begin).count();
        exceeded+=int(times[i]>budget);
        checksum+=left[i%block];
    }
    for(auto& e:engines) if(!std::isfinite(checksum) || e->meters.faults || !e->meters.modelOk) {
        std::fprintf(stderr,"Non-finite result or inference fault.\n");std::exit(1);
    }
    const double mean=std::accumulate(times.begin(),times.end(),0.)/times.size();
    std::sort(times.begin(),times.end());
    auto q=[&](double v){return times[size_t(std::ceil(v*times.size()))-1];};
    const auto& g=engines.front()->geometry();
    const auto shared=modelBytes();
    std::printf("%s,%s,%s,%s,%d,%d,%d,%d,%d,%d,%d,%.5f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%d,%.8f,%.8f,%zu,%zu,%zu\n",
        qualities[profile].data(),names[index],g.deep()?"DFN3":"FastMask",hasAVX2()?"AVX2_FMA":"baseline",
        sr,block,options.channels,options.instances,int(options.display),total,g.latency(),1000.*g.latency()/sr,
        budget,mean,q(.5),q(.95),q(.99),times.back(),exceeded,mean/budget,budget/mean,
        engines.front()->storageBytes(),shared,workingSet());
    std::fflush(stdout);
}
}
int main(int argc,char** argv) {
    const auto o=parse(argc,argv);
    Engines engines;
    for(int i=0;i<o.instances;++i) engines.emplace_back(std::make_unique<Engine>());
    std::puts("quality,case,profile_model,cpu_capability,rate,block,channels,instances,metering,blocks,delay_samples,"
              "delay_ms,budget_us,mean_us,p50_us,p95_us,p99_us,max_us,overruns,rtf,realtime_multiple,"
              "engine_bytes_each,shared_dfn_bytes,process_resident_bytes");
    int rows=0;
    constexpr int rates[]={44100,48000,88200,96000},blocks[]={64,128,256,512,1024};
    for(int sr:rates) {
        if(!o.matrix && o.rate!=sr) continue;
        for(int j=0;j<(o.matrix?5:1);++j) {
            const int bs=o.matrix?blocks[j]:o.block;
            const Material audio(sr,bs);
            for(int q=0;q<4;++q) {
                if(o.profile!="all" && o.profile!=qualities[q]) continue;
                for(int k=0;k<int(std::size(names));++k) {
                    if(o.only!="all" && o.only!=names[k]) continue;
                    if(o.matrix && !o.full && o.only=="all" && k!=Denoise && k!=11) continue;
                    run(engines,o,sr,bs,q,k,audio);
                    ++rows;
                }
            }
        }
    }
    if(!rows) help(2);
    return 0;
}
