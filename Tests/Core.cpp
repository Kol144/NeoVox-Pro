#include "Test.h"
#include "DSP/Engine.h"
#include "Presets/State.h"
#include <random>
#include <numbers>

using namespace nv;
static void checkState() {
    for(int n=0;n<permutations;++n) REQUIRE(encodeOrder(decodeOrder(n))==n);
    Session s;
    s.bank=1;
    s.current().set(DeClip,Enabled,1);
    s.current().set(Order,128184);
    s.current().set(BandSolo+3,1);
    s.current().set(Profile,3);
    s.ui.language=1;
    s.ui.height=900;
    s.banks[0].set(DeReverb,Release,727);
    auto p=codec::encode(s);
    Session r;
    REQUIRE(codec::decode(p.data(),r));
    REQUIRE(s==r);
    for(size_t n=0;n<p.size;++n) {
        REQUIRE(!codec::decode(p.data().first(n),r));
        p.bytes[n]^=0x40;
        REQUIRE(!codec::decode(p.data(),r));
        p.bytes[n]^=0x40;
        REQUIRE(s==r);
    }
    auto preset=codec::encode(s,true);
    Session u;
    REQUIRE(codec::decode(preset.data(),u,true));
    REQUIRE(s.current()==u.current());
    REQUIRE(u.ui==DisplayOptions{});
    REQUIRE(!codec::decode(preset.data(),u,false));
    for(auto& d:specs()) if(d.valid()) {
        REQUIRE(std::abs(d.plain(d.normalize(d.initial))-d.initial)<1e-4);
        REQUIRE(d.plain(NAN)==d.initial);
    }
    std::printf("All %d chain permutations, parameter bounds, CRC and state round trips passed.\n",permutations);
}
static void checkTransform() {
    Transform fft;
    std::mt19937 rng(114);
    for(int n:{64,384,512,768,882,960,1024,1764,1920,3840,4096}) {
        fft.prepare(n);
        std::vector<float> x(n),out(n);
        std::vector<Complex> spec(n/2+1);
        for(auto& v:x) v=std::uniform_real_distribution<float>(-1,1)(rng);
        fft.forward(x.data(),spec.data());
        for(int k: {0,1,7,n/2-3,n/2}) {
            std::complex<double> ref{};
            for(int i=0;i<n;++i) ref+=double(x[i])*std::polar(1.,-2*std::numbers::pi*k*i/n);
            REQUIRE(std::abs(ref-std::complex<double>(spec[k]))<.0002);
        }
        fft.inverse(spec.data(),out.data());
        for(int i=0;i<n;++i) REQUIRE(std::abs(out[i]-x[i])<2e-6f);
    }
    std::puts("FFT phase, magnitude and inverse tested on 11 lengths.");
}
static void checkSizes() {
    Transform fft;
    std::mt19937 rng(80121);
    double maxPhaseError=0, maxTimeError=0;
    int count=0;
    for(int n=2;n<=8192;n+=2) {
        if(!Transform::supported(n)) continue;
        ++count;
        fft.prepare(n);
        std::vector<float> x(n),out(n),window(n);
        std::vector<Complex> spec(n/2+1);
        for(int i=0;i<n;++i) {
            x[i]=std::uniform_real_distribution<float>(-1,1)(rng);
            window[i]=float(std::sin(std::numbers::pi*(i+.5)/n));
        }
        fft.forward(x.data(),spec.data(),window.data());
        REQUIRE(spec[0].imag()==0 && spec.back().imag()==0);
        const int k=int(rng()%(n/2+1));
        std::complex<double> ref{};
        for(int i=0;i<n;++i) ref+=double(x[i]*window[i])*std::polar(1.,-2*std::numbers::pi*k*i/n);
        maxPhaseError=std::max(maxPhaseError,std::abs(ref-std::complex<double>(spec[k])));
        fft.inverse(spec.data(),out.data());
        for(int i=0;i<n;++i) maxTimeError=std::max(maxTimeError,std::abs(double(x[i]*window[i]-out[i])));
    }
    std::printf("All %d supported even lengths to 8192, max complex error %.8g, max inverse error %.8g.\n",
                count,maxPhaseError,maxTimeError);
    REQUIRE(maxPhaseError<.0002 && maxTimeError<2.e-6);
}
static void checkStreaming() {
    auto engine=std::make_unique<Engine>();
    std::mt19937 rng(115);
    int cases=0;
    for(int sr:{44100,48000,88200,96000}) for(int channels:{1,2}) for(int q=0;q<4;++q) {
        Settings s;
        s.set(Denoise,Enabled,0);
        s.set(Profile,float(q));
        engine->prepare(sr,channels,s.quality());
        int d=engine->latency();
        if(s.quality()==Quality::Live) REQUIRE(d*100<=sr);
        for(int block:{64,128,256,512,1024,0}) {
            engine->reset();
            int len=3*d+271;
            std::vector<float> x(len),y(len),a(len),b(len);
            for(auto& v:x) v=std::uniform_real_distribution<float>(-.9f,.9f)(rng);
            for(int i=0;i<len;++i) a[i]=-.7f*x[i];
            for(int i=0;i<len;) {
                int n=std::min(len-i,block ? block : int(rng()%687+1));
                const float* in[]={x.data()+i,a.data()+i};
                float* out[]={y.data()+i,b.data()+i};
                engine->process(in,out,n,s);
                i+=n;
            }
            for(int i=0;i<len;++i) {
                REQUIRE(std::abs(y[i]-(i<d?0:x[i-d]))<1e-6f);
                if(channels==2) REQUIRE(std::abs(b[i]-(i<d?0:a[i-d]))<1e-6f);
            }
            cases++;
        }
    }
    std::printf("%d streaming/latency/identity cases passed.\n",cases);
}
static void checkHum() {
    Settings s;
    s.set(Denoise,Enabled,0);
    s.set(DeHum,Enabled,1);
    s.set(DeHum,Amount,100);
    auto e=std::make_unique<Engine>();
    for(float f:{50.f,60.f,50.4f,59.6f}) {
        e->prepare(48000,1,Quality::Balanced);
        std::vector<float> x(48000*3),y(x.size());
        for(size_t i=0;i<x.size();++i) x[i]=.25f*float(std::sin(i*f*2*std::numbers::pi/48000));
        const float* in=x.data(); float* out=y.data();
        e->process(&in,&out,int(x.size()),s);
        double ei=0,eo=0;
        for(int i=96000;i<144000;++i) { ei+=x[i]*x[i]; eo+=y[i]*y[i]; }
        std::printf("DeHum %.1f Hz tracked %.2f attenuation %.1f dB\n",f,e->meters.humHz.load(),10*std::log10(ei/eo));
        REQUIRE(eo<ei*.02);
        REQUIRE(std::abs(e->meters.humHz.load()-f)<.2f);
    }
    for(bool inverted:{false,true}) {
        e->prepare(48000,2,Quality::Balanced);
        double ei=0,eo=0;
        for(int pass=0;pass<300;++pass) {
            std::array<float,480> l,r;
            for(int i=0;i<480;++i) {
                r[i]=.25f*float(std::sin((i+480*pass)*60.32*2*std::numbers::pi/48000));
                l[i]=inverted?-r[i]:0.f;
                if(pass>=200) ei+=r[i]*r[i];
            }
            float* audio[]={l.data(),r.data()};
            e->process(audio,audio,480,s);
            for(int i=0;i<480;++i) {
                if(pass>=200) eo+=r[i]*r[i];
                REQUIRE(inverted ? std::abs(l[i]+r[i])<1.e-6f : l[i]==0.f);
            }
        }
        std::printf("Stereo hum %s, attenuation %.1f dB\n",inverted?"inverted":"right only",10*std::log10(ei/eo));
        REQUIRE(eo<ei*.02 && std::abs(e->meters.humHz.load()-60.32f)<.2f);
    }
}
int main() { checkState(); checkTransform(); checkSizes(); checkStreaming(); checkHum(); }
