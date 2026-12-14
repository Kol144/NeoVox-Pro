#include "Test.h"
#include "Neural/Dfn.h"
#include "Neural/Speech.h"
#include <random>
#include <cmath>
#include <algorithm>
#include <chrono>
#include <memory>

using namespace nv;
namespace {
void stereoAlignment() {
    // When each bin lives on only one side, the common gain must be the
    // estimate for the side heard two hops ago, not the next contributor.
    const auto both=Geometry::make(48000,2,Quality::Ultra);
    const auto mono=Geometry::make(48000,1,Quality::Ultra);
    auto stereo=std::make_unique<Speech>();
    auto left=std::make_unique<Speech>();
    auto right=std::make_unique<Speech>();
    std::mt19937 rng(1861);
    std::uniform_real_distribution<float> z(-2.f,2.f);
    for(int pass=0;pass<2;++pass) {
        stereo->prepare(both); left->prepare(mono); right->prepare(mono);
        Spectra x{},r{};
        for(int frame=0;frame<17;++frame) {
            for(int k=0;k<both.bins();++k) {
                const int side=((k+frame+pass)/2)%2;
                x[side][k]={z(rng),z(rng)};
                x[1-side][k]={};
            }
            r[0]=x[1];
            for(int phase=0;phase<3;++phase) {
                REQUIRE(left->step(phase,x,mono));
                REQUIRE(right->step(phase,r,mono));
            }
            for(int phase=0;phase<6;++phase) REQUIRE(stereo->step(phase,x,both));
            REQUIRE(stereo->ready()==(frame>=2));
            if(frame<2) continue;
            for(int k=0;k<both.bins();++k) {
                const int side=((k+frame-2+pass)/2)%2;
                REQUIRE(stereo->gains[k]==(side?right:left)->gains[k]);
            }
        }
    }
    std::puts("Linked Ultra weights follow the two-hop target for 14430 independent bin comparisons.");
}
}
int main(int argc,char** argv) {
    REQUIRE(argc==2);
    stereoAlignment();
    for(bool fallback:{true,false}) {
        auto model=std::make_unique<Dfn>(fallback);
        REQUIRE(model->valid());
        for(int pass=0;pass<2;++pass) {
            model->reset();
            FILE* f=std::fopen(argv[1],"rb");
            REQUIRE(f);
            float worstMask=0,worstTap=0,worstSnr=0;
            auto start=std::chrono::steady_clock::now();
            for(int t=0;t<21;++t) {
                Dfn::ErbBands erb;
                Dfn::Features features;
                Dfn::Output expected,actual;
                auto read=[&](auto& a) { REQUIRE(std::fread(a.data(),4,a.size(),f)==a.size()); };
                read(erb); read(features); read(expected.mask); read(expected.filter);
                REQUIRE(std::fread(&expected.localSnr,4,1,f)==1);
                REQUIRE(model->infer(erb,features,actual));
                for(int i=0;i<32;++i) worstMask=std::max(worstMask,std::abs(actual.mask[i]-expected.mask[i]));
                for(int i=0;i<960;++i) worstTap=std::max(worstTap,std::abs(actual.filter[i]-expected.filter[i]));
                worstSnr=std::max(worstSnr,std::abs(actual.localSnr-expected.localSnr));
            }
            const auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
            std::fclose(f);
            std::printf("DFN3 pass=%d avx2=%d max error mask=%g taps=%g SNR=%g ms/frame=%.3f\n",
                        pass,!fallback&&hasAVX2(),worstMask,worstTap,worstSnr,ms/21);
            REQUIRE(worstMask<.0002f && worstTap<.0002f && worstSnr<.002f);
        }
    }
}
