#include "DSP/Engine.h"
#include <charconv>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif

using namespace nv;
namespace {
int integer(std::string_view x) {
    int value=0;
    auto r=std::from_chars(x.data(),x.data()+x.size(),value);
    if(r.ec!=std::errc{} || r.ptr!=x.data()+x.size()) throw std::invalid_argument("Invalid integer");
    return value;
}
}
int main(int argc,char** argv) try {
    if(argc<5) {
        std::fprintf(stderr,"render RATE CHANNELS BLOCK REFERENCE [id=value] ... < input.f32 > aligned.f32\n");
        return 2;
    }
#ifdef _WIN32
    _setmode(_fileno(stdin),_O_BINARY);
    _setmode(_fileno(stdout),_O_BINARY);
#endif
    const int sr=integer(argv[1]), channels=integer(argv[2]), block=integer(argv[3]), ref=integer(argv[4]);
    if(!Engine::validRate(sr) || channels<1 || channels>2 || block<0 || block>16384 || ref<0 || ref>1)
        throw std::invalid_argument("Invalid format");
    Settings s;
    for(int i=5;i<argc;++i) {
        std::string arg(argv[i]);
        auto eq=arg.find('=');
        if(eq==std::string::npos) throw std::invalid_argument("Missing value");
        const int p=integer(arg.substr(0,eq));
        const float v=std::stof(arg.substr(eq+1));
        if(!validId(p) || specs()[p].clamp(v)!=v) throw std::invalid_argument("Bad parameter: "+arg);
        s.set(p,v);
    }
    auto engine=std::make_unique<Engine>();
    engine->prepare(sr,channels,s.quality());
    const int delay=engine->latency();
    const int frame=channels+ref;
    const int maxBlock=block?block:1024;
    std::vector<float> io(maxBlock*frame);
    std::array<std::vector<float>,3> buffers;
    for(auto& v:buffers) v.resize(maxBlock);
    int flush=delay,skip=delay;
    unsigned seed=1209;
    for(;;) {
        int n=block?block:int(1+(seed=seed*1664525u+1013904223u)%1024);
        int got=int(std::fread(io.data(),sizeof(float)*frame,n,stdin));
        if(got==0) {
            if(std::ferror(stdin)) return 3;
            if(flush<=0) break;
            got=std::min(n,flush);
            std::fill_n(io.begin(),got*frame,0.f);
            flush-=got;
        }
        for(int i=0;i<got;++i) for(int c=0;c<frame;++c) buffers[c][i]=io[i*frame+c];
        float* y[]={buffers[0].data(),buffers[1].data()};
        const float* x[]={y[0],y[1]};
        engine->process(x,y,got,s,ref?buffers[channels].data():nullptr);
        int first=std::min(got,skip);
        skip-=first;
        for(int i=first;i<got;++i) for(int c=0;c<channels;++c) io[(i-first)*channels+c]=y[c][i];
        if(std::fwrite(io.data(),sizeof(float)*channels,got-first,stdout)!=size_t(got-first)) return 4;
    }
    if(!engine->meters.modelOk || engine->meters.faults.load()) return 5;
    return std::fflush(stdout)==0 ? 0 : 6;
} catch(const std::exception& e) { std::fprintf(stderr,"%s\n",e.what()); return 1; }
