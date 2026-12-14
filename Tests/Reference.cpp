#include "HostIO.h"
#include <numbers>
#include <random>

// Exercise the VST3 bus itself. Two independent references leak at different
// levels into each microphone. Duplicated and inverted stereo references make
// the unregularised covariance singular. Silent channels contain invalid data.
namespace {
using namespace test;
using namespace nv;
enum Routing { leftOnly,rightOnly,independent,duplicate,inverted };
template<class T> void run(Host& host,Routing route,int channels) {
    constexpr int n=256, sr=48000;
    Session s;
    s.current().set(Denoise,Enabled,0);
    s.current().set(DeBleed,Enabled,1);
    s.current().set(DeBleed,Amount,100);
    s.current().set(DeBleed,Preserve,12);
    host.restore(s);
    host.start(sr,channels,n,precision<T>,V::kOffline,2);
    int delay=int(host.processor->getLatencySamples());
    std::mt19937 rng(1735);
    std::normal_distribution<float> noise(0,.053f);
    double before=0,after=0;
    auto voice=[](int t) { return .08*std::sin((2*std::numbers::pi*181/sr)*t); };
    std::array<T,n> l,r,a,b;
    T* io[]={l.data(),r.data()};
    for(int offset=0;offset<sr*2;offset+=n) {
        for(int i=0;i<n;++i) {
            a[i]=route==rightOnly?T(0):noise(rng);
            b[i]=route==leftOnly?T(0):route==duplicate?a[i]:route==inverted?-a[i]:noise(rng);
            l[i]=T(voice(offset+i)+.77*a[i]+.56*b[i]);
            r[i]=T(voice(offset+i)-.59*a[i]+.87*b[i]);
            if(offset>=sr/2) for(int c=0;c<channels;++c) before+=std::pow(io[c][i]-voice(offset+i),2);
            if(route==rightOnly) a[i]=T(NAN);
            if(route==leftOnly) b[i]=T(NAN);
        }
        process<T>(host,io,io,channels,n,a.data(),V::kOffline,nullptr,0,b.data(),
                   route==leftOnly?2u:route==rightOnly?1u:0u);
        if(offset>=sr/2) for(int c=0;c<channels;++c) for(int i=0;i<n;++i) {
            check(std::isfinite(io[c][i]),"stereo reference finite output");
            after+=std::pow(io[c][i]-voice(offset+i-delay),2);
        }
    }
    host.stop();
    const double change=10*std::log10(before/after);
    std::printf("DeBleed route %d, %d channel(s) %zu-bit, residual reduction %.2f dB\n",
                int(route),channels,sizeof(T)*8,change);
    check(change>7,"stereo reference cancellation");
}
}
int main(int argc,char** argv) {
    test::check(argc==2,"reference_tests module");
    test::Library lib(argv[1]);
    test::Host host(lib);
    for(auto routing:{leftOnly,rightOnly,independent,duplicate,inverted}) for(int channels:{1,2}) {
        run<float>(host,routing,channels);
        run<double>(host,routing,channels);
    }
}
