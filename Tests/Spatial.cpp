#include "Test.h"
#include "DSP/Engine.h"
#include <memory>
#include <numbers>
#include <vector>

// Single coherent voices should keep their L/R amplitude ratio. Include
// hard pans, inverted polarity, a moving source and a non-power-of-two block.
int main() {
    using namespace nv;
    auto engine=std::make_unique<Engine>();
    constexpr float positions[][2]={{1,0},{0,1},{1,-1},{.32f,1},{1,.35f},{1,1}};
    size_t compared=0;
    float peak=0,leak=0,worst=0;
    for(int sr:{44100,48000,88200,96000}) for(auto q:{Quality::Eco,Quality::Balanced,Quality::Ultra,Quality::Live}) {
        engine->prepare(sr,2,q);
        Settings s;
        s.set(Profile,float(q));
        s.set(Denoise,Enabled,0);
        s.set(Isolation,Enabled,1);
        s.set(Isolation,Amount,85);
        const int h=engine->geometry().hop();
        const int segment=16*h;
        const int count=segment*int(std::size(positions));
        const int length=count+engine->latency();
        std::vector<float> left(length),right(length);
        for(int i=0;i<count;++i) {
            double t=2*std::numbers::pi*i/sr;
            const float voice=float(.24*std::sin(203*t)+.06*std::sin(407*t)+.08*std::sin(813*t));
            auto pan=positions[i/segment];
            left[i]=voice*pan[0];right[i]=voice*pan[1];
        }
        for(int i=0;i<length;i+=173) {
            float* io[]={left.data()+i,right.data()+i};
            engine->process(io,io,std::min(173,length-i),s);
        }
        for(int i=0;i<count;++i) {
            if(i%segment<2*h || i%segment>=segment-2*h) continue;
            const float l=left[i+engine->latency()],r=right[i+engine->latency()];
            REQUIRE(std::isfinite(l) && std::isfinite(r));
            auto pan=positions[i/segment];
            const float residual=std::abs(pan[1]*l-pan[0]*r);
            worst=std::max(worst,residual);
            peak=std::max({peak,std::abs(l),std::abs(r)});
            if(pan[0]==0 || pan[1]==0) leak=std::max(leak,residual);
            ++compared;
        }
        REQUIRE(engine->meters.neuralFrames>0 && !engine->meters.faults);
    }
    std::printf("Spatial test. %zu samples, peak %g, silent side %g, max pan error %g.\n",
                compared,peak,leak,worst);
    REQUIRE(peak>.02f && worst<3.e-6f && leak<1.e-7f);
}
