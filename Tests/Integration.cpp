#include "HostIO.h"
#include "DSP/Engine.h"
#include "Presets/Factory.h"
#include "public.sdk/source/vst/hosting/parameterchanges.h"
#include <numbers>
#include <random>
#include <string>

namespace {
using namespace test;
using namespace nv;
constexpr int sizes[]={64,128,256,512,1024,0};
constexpr int rates[]={44100,48000,88200,96000};
constexpr int quantum=1024;
void inspect(Host& h) {
    check(h.component->getBusCount(V::kAudio,V::kInput)==2,"two input buses");
    check(h.component->getBusCount(V::kAudio,V::kOutput)==1,"one output bus");
    V::BusInfo descriptor{};
    ok(h.component->getBusInfo(V::kAudio,V::kInput,1,descriptor),"reference descriptor");
    check(descriptor.busType==V::kAux && !(descriptor.flags&V::BusInfo::kDefaultActive),"aux reference is opt-in");
    V::SpeakerArrangement a=V::SpeakerArr::kStereo,b=V::SpeakerArr::kMono;
    check(h.processor->setBusArrangements(&a,1,&b,1)==S::kResultFalse,"reject mixed layouts");
    const auto session=h.state();
    std::array<bool,numParams> seen{};
    for(int i=0;i<h.control->getParameterCount();++i) {
        V::ParameterInfo info{};
        ok(h.control->getParameterInfo(i,info),"descriptor");
        const int id=int(info.id);
        check(validId(id) && !seen[id],"parameter ID");
        seen[id]=true;
        check((id==Profile)==!(info.flags&V::ParameterInfo::kCanAutomate),"automation flags");
        check((id==MasterBypass)==bool(info.flags&V::ParameterInfo::kIsBypass),"bypass flag");
        check(info.stepCount==specs()[id].steps(),"parameter steps");
        check(std::abs(h.get(id)-specs()[id].normalize(specs()[id].initial))<1.e-6,"default normalization");
        for(double v:{0.,.372,1.}) {
            h.set(id,v);
            check(std::abs(h.get(id)-specs()[id].normalize(specs()[id].plain(v)))<2.e-6,"host value range");
        }
    }
    for(int i=0;i<numParams;++i) check(validId(i)==seen[i],"exposed parameters");
    h.restore(session);
    check(h.control->setParamNormalized(Profile,NAN)!=S::kResultTrue,"non-finite host parameter");
    check(h.control->setParamNormalized(999999,0)!=S::kResultTrue,"unknown parameter");
    std::printf("%d unique host parameters and both bus layouts checked.\n",h.control->getParameterCount());
}
void persistence(Host& a,Host& b) {
    Session s;
    s.banks[0]=factory()[14].sound;
    s.banks[1]=factory()[15].sound;
    s.ui.language=1;s.ui.theme=4;s.ui.advanced=1;s.ui.view=4;s.ui.width=1284;s.ui.height=850;
    s.bank=1;
    s.current().set(Order,173211);
    s.current().set(Crossovers+2,1127);
    s.current().set(BandDepth+5,23.25f);
    a.restore(s);
    check(a.state()==s,"state roundtrip");
    S::MemoryStream packet;
    ok(a.component->getState(&packet),"serialize A");
    ok(packet.seek(0,S::IBStream::kIBSeekSet,nullptr),"rewind");
    ok(b.component->setState(&packet),"deserialize B");
    check(b.state()==s,"new instance recall");
    b.set(MasterMix,0);
    check(a.state()==s && b.state()!=s,"instance isolation");
    const auto saved=b.state();
    for(auto count:{0,1,15,16,int(packet.getSize())-1,int(packet.getSize())}) {
        S::MemoryStream bad(packet.getData(),count);
        if(count==packet.getSize()) packet.getData()[count-1]^=1;
        check(b.component->setState(&bad)!=S::kResultTrue,"reject broken stream");
        check(b.state()==saved,"transactional failed load");
    }
    Session fresh;
    a.restore(fresh);b.restore(fresh);
    std::puts("Project recall into a second instance, partial reads, CRC rejection and isolation passed.");
}
template<class T> void alignment(Host& host) {
    std::mt19937 rng(1475);
    int renders=0;
    for(int rate:rates) for(int channels:{1,2}) for(int q=0;q<4;++q) {
        Session s;
        s.current().set(Profile,float(q));
        s.current().set(MasterBypass,1);
        host.restore(s);
        const int delay=Geometry::make(rate,channels,Quality(q)).latency();
        for(int block:sizes) {
            int mode=renders%2?V::kRealtime:V::kOffline;
            host.start(rate,channels,block?block:quantum,precision<T>,mode);
            check(int(host.processor->getLatencySamples())==delay,"reported latency");
            check(host.processor->getTailSamples()>=unsigned(delay),"reported tail");
            const int total=2*delay+2201;
            std::array<std::vector<T>,2> in,out;
            for(int c=0;c<channels;++c) {
                in[c].resize(total);out[c].resize(total);
                for(auto& x:in[c]) x=T(std::uniform_real_distribution<float>(-.8f,.8f)(rng));
                in[c][0]=T(.987f);
            }
            for(int i=0;i<total;) {
                int n=std::min(total-i,block?block:int(1+rng()%quantum));
                T* x[]={in[0].data()+i,channels>1?in[1].data()+i:nullptr};
                T* y[]={out[0].data()+i,channels>1?out[1].data()+i:nullptr};
                process<T>(host,x,y,channels,n,nullptr,mode);
                i+=n;
            }
            for(int c=0;c<channels;++c) for(int i=0;i<total;++i)
                check(out[c][i]==(i<delay?T{}:in[c][i-delay]),"bypass timing/data");
            host.stop();
            ++renders;
        }
    }
    std::printf("%d mono/stereo, realtime/offline bypass renders matched sample by sample (%zu-bit host).\n",renders,sizeof(T)*8);
}
template<class T> void compare(Host& h) {
    auto engine=std::make_unique<Engine>();
    std::mt19937 rng(7068);
    double maxError=0,delta=0;
    int count=0;
    for(int sr:rates) for(int q=0;q<4;++q) for(int channels:{1,2}) {
        Session s;
        s.current()=factory()[15].sound;
        s.current().set(Profile,float(q));
        if(q%2) s.current().set(Order,permutations-1);
        h.restore(s);
        h.start(sr,channels,quantum,precision<T>,V::kOffline,true);
        engine->prepare(sr,channels,Quality(q));
        std::array<T,quantum> left,right,ref,y1,y2;
        T* audio[]={left.data(),right.data()};
        T* expected[]={y1.data(),y2.data()};
        for(int offset=0;offset<sr/5;) {
            int n=1+int(rng()%quantum);
            for(int i=0;i<n;++i) {
                double t=2*std::numbers::pi*(i+offset)/sr;
                auto noise=std::uniform_real_distribution<float>(-.054f,.054f)(rng);
                T v=T(.21*std::sin(212*t)+.06*std::cos(430*t)+.04*std::sin(50*t));
                ref[i]=T(.14*std::sin(938*t)+noise);
                left[i]=T(std::clamp(double(v+.6*ref[i]+noise),-.28,.28));
                right[i]=T(.73*v-.05*ref[i]+noise);
                if((i+offset)%3264==0) left[i]=.87f;
            }
            engine->process(audio,expected,n,s.current(),ref.data());
            process(h,audio,audio,channels,n,ref.data());
            for(int c=0;c<channels;++c) for(int i=0;i<n;++i) {
                check(std::isfinite(audio[c][i]),"render produced non-finite output");
                maxError=std::max(maxError,std::abs(double(audio[c][i]-expected[c][i])));
                delta+=std::abs(audio[c][i]);
            }
            offset+=n;
        }
        h.stop();++count;
    }
    std::printf("%d offline renders of the nine stages with auxiliary reference, in-place, %zu-bit. Largest engine delta %.9g.\n",
        count,sizeof(T)*8,maxError);
    check(maxError<1.e-5 && delta>10,"integrated DSP vs engine");
}
void automate(Host& h) {
    Session config;
    config.current().set(Denoise,Enabled,0);
    h.restore(config);
    h.start(48000,1,quantum,V::kSample32,V::kRealtime);
    int latency=int(h.processor->getLatencySamples());
    int requests=h.handler.restarts;
    h.set(Profile,1.);
    check(h.handler.restarts==requests+1,"profile requests host restart");
    check(int(h.processor->getLatencySamples())==latency,"no delay jump while active");
    h.stop();
    h.start(48000,1,quantum,V::kSample32,V::kRealtime);
    check(h.processor->getLatencySamples()==384,"live latency after reactivation");
    std::array<float,quantum> audio{},expected{};
    auto e=std::make_unique<Engine>();
    e->prepare(48000,1,Quality::Live);
    auto s=h.state().current();
    float* src=audio.data();float* dst=expected.data();
    V::ParameterChanges changes(4);
    S::int32 rank=0;
    auto* out=changes.addParameterData(Trim,rank);
    auto* mix=changes.addParameterData(MasterMix,rank);
    auto* quality=changes.addParameterData(Profile,rank);
    auto* invalid=changes.addParameterData(999999,rank);
    ok(out->addPoint(17,0.,rank),"gain event");
    ok(out->addPoint(279,1.,rank),"gain event");
    ok(out->addPoint(471,NAN,rank),"nonfinite event");
    ok(out->addPoint(768,.25,rank),"gain event");
    ok(mix->addPoint(279,0.,rank),"mix event");
    ok(quality->addPoint(148,0.,rank),"quality event");
    ok(invalid->addPoint(38,.92,rank),"invalid event");
    for(int block=0;block<5;++block) {
        std::fill(audio.begin(),audio.end(),.22f);
        auto part=[&](int from,int to){
            const auto* x=src+from;
            auto* y=dst+from;
            e->process(&x,&y,to-from,s);
        };
        if(block==3) {
            part(0,17);
            s.set(Trim,-24);part(17,279);
            s.set(Trim,12);s.set(MasterMix,0);part(279,768);
            s.set(Trim,-15);part(768,quantum);
        } else part(0,quantum);
        process<float>(h,&src,&src,1,quantum,nullptr,V::kRealtime,block==3?&changes:nullptr);
        for(int i=0;i<quantum;++i) check(std::abs(audio[i]-expected[i])<1.e-6f,"automation offset");
    }
    check(h.state().current()==s,"automation project recall");
    check(h.handler.restarts==requests+1,"ignore automated profile");
    std::fill(audio.begin(),audio.end(),.5f);
    process<float>(h,&src,&src,1,quantum,nullptr,V::kRealtime,nullptr,1);
    check(std::all_of(audio.begin()+384,audio.end(),[](float v){return std::abs(v)<1.e-7f;}),"skip silent input");
    h.stop();
    std::puts("Host reconfiguration, exact event offsets, simultaneous changes and silent flags passed.");
}
}
int main(int argc,char** argv) {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    test::check(argc==2,"host_tests module");
    test::Library lib(argv[1]);
    test::Host a(lib),b(lib);
    inspect(a);
    persistence(a,b);
    alignment<float>(a);
    alignment<double>(b);
    compare<float>(a);
    compare<double>(b);
    automate(a);
    std::puts("VST3 integration passed.");
}
