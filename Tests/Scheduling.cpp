#include "Test.h"
#include "DSP/Engine.h"
#include "Presets/Factory.h"
#include <random>
#include <vector>

// The sequence of sample positions completely determines DSP state. Neither
// buffer subdivision nor opening the monitor may affect the rendered signal.
namespace {
using namespace nv;
using Pair=std::array<std::vector<float>,2>;
Pair run(Engine& e,const Pair& input,int rate,Quality profile,int block,bool visible) {
    auto output=input;
    auto s=factory().back().sound;
    s.set(Profile,float(profile));
    e.prepare(rate,2,profile);
    e.meters.monitor.discard();
    e.meters.monitor.enabled=visible;
    const auto g=e.geometry();
    const int h=g.hop();
    const int expected=profile==Quality::Live?384*(rate>48000?2:1):
                       profile==Quality::Eco?768*(rate>48000?2:1):rate/20;
    REQUIRE(e.latency()==expected);
    const int total=int(input[0].size());
    const int points[]={0,7*h+1,9*h-1,12*h+h/2,14*h-2,18*h+18,24*h+1,26*h,31*h,37*h-2,total};
    for(size_t segment=0;segment+1<std::size(points);++segment) {
        switch(segment) {
            case 1:s.set(Order,342103);break;
            case 2:s.set(BandEnabled+2,0);s.set(Isolation,Amount,80);break;
            case 3:s.set(MasterMix,0);break;
            case 4:s.set(Denoise,Enabled,0);s.set(Isolation,Bypass,1);break;
            case 5:s.set(MasterMix,100);s.set(Order,14764);break;
            case 6:s.set(Denoise,Enabled,1);s.set(Isolation,Bypass,0);break;
            case 7:s.set(DeHum,Mode,3);s.set(DeHum,Frequency,54.2f);break;
            case 8:s.set(MasterBypass,1);break;
            case 9:s.set(MasterBypass,0);break;
            default:break;
        }
        for(int i=points[segment];i<points[segment+1];) {
            const int n=std::min(block,points[segment+1]-i);
            auto* l=output[0].data()+i;
            auto* r=output[1].data()+i;
            float* io[]={l,r};
            e.process(io,io,n,s,input[0].data()+i,input[1].data()+i);
            i+=n;
        }
    }
    REQUIRE(!e.meters.faults && e.meters.neuralFrames>0);
    // Stop in the middle of a recurrent update and flush into silence.
    e.reset();
    std::vector<float> z(14*h);
    float* io[]={z.data(),z.data()+7*h};
    e.process<float>(nullptr,io,7*h,s);
    for(float sample:z) REQUIRE(sample==0);
    return output;
}
}
int main() {
    auto engine=std::make_unique<Engine>();
    std::mt19937 rng(8819);
    int count=0;
    for(int rate:{44100,48000,88200,96000}) for(auto q:{Quality::Eco,Quality::Balanced,Quality::Ultra,Quality::Live}) {
        Pair input;
        const int length=43*Geometry::make(rate,2,q).hop()-11;
        for(auto& v:input) {
            v.resize(length);
            for(auto& sample:v) sample=std::uniform_real_distribution<float>(-.2f,.2f)(rng);
        }
        auto reference=run(*engine,input,rate,q,47,false);
        for(int n:{63,128,1024,2059}) {
            auto actual=run(*engine,input,rate,q,n,true);
            REQUIRE(reference==actual);
            ++count;
        }
    }
    std::printf("%d stereo automated renders matched bit-for-bit across block boundaries, monitor states and resets.\n",count);
}
