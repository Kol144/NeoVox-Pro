#include "Test.h"
#include "Neural/Dfn.h"
#include <cmath>
#include <algorithm>
#include <chrono>
#include <memory>

using namespace nv;
int main(int argc,char** argv) {
    REQUIRE(argc==2);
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
