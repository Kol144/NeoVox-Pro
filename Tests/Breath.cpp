#include "Test.h"
#include "DSP/Engine.h"
#include <algorithm>
#include <cmath>
#include <memory>
#include <numbers>
#include <random>
#include <vector>

using namespace nv;
namespace {
using Wave=std::vector<float>;

// Quiet intake, short fricative and a second voiced onset. The low-frequency
// component represents fan rumble under the intake and is deliberately strong.
Wave scene(int rate,float scale) {
    Wave audio(rate*2);
    std::mt19937 rng(1357911);
    float slow=0,fast=0,twice=0,previous=0;
    const auto pole=[rate](float f){ return 1-std::exp(-2*std::numbers::pi_v<float>*f/rate); };
    const float a=pole(450),b=pole(2550);
    for(int i=0;i<int(audio.size());++i) {
        const double t=double(i)/rate,phase=2*std::numbers::pi*t;
        const float noise=float(int(rng()%65536)-32768)/32768;
        slow+=a*(noise-slow);
        fast+=b*(noise-fast);
        twice+=b*(fast-twice);
        float sample=0;
        if(t<.5 || (t>1.18 && t<1.6))
            sample=float(.15*std::sin(190*phase)+.055*std::sin(380*phase)+.026*std::sin(950*phase));
        if(t>.55 && t<1.04) {
            const float burst=float(std::sin(std::numbers::pi*(t-.55)/.49));
            sample=burst*(.009f*(twice-slow)+.001f*float(std::sin(83*phase)));
        }
        if(t>=1.04 && t<=1.18)
            sample=.006f*(noise-previous);
        audio[i]=sample*scale;
        previous=noise;
    }
    return audio;
}

Wave apply(Engine& engine,const Wave& input,const Settings& s,int rate,int block) {
    engine.prepare(rate,1,s.quality());
    const int lag=engine.latency();
    Wave src=input, dst(input.size()+lag);
    src.resize(dst.size());
    for(int i=0;i<int(src.size());i+=block) {
        const float* x=src.data()+i;
        float* y=dst.data()+i;
        engine.process(&x,&y,std::min(block,int(src.size())-i),s);
    }
    dst.erase(dst.begin(),dst.begin()+lag);
    return dst;
}

double attenuation(const Wave& src,const Wave& dst,int rate,double start,double end) {
    double before=1.e-20,after=1.e-20;
    for(int i=int(start*rate);i<int(end*rate);++i) {
        before+=src[i]*src[i];
        after+=dst[i]*dst[i];
    }
    return 10*std::log10(before/after);
}

// Compare identical room tone with and without a rise in the breathing band.
// Keeping the ambient level steady avoids pumping in the gaps between words.
void roomTone(Engine& engine,int q) {
    constexpr int rate=48000;
    Wave bed(3*rate),withBreath(3*rate);
    std::mt19937 rng(8071);
    float low=0,high=0,smoothed=0;
    for(int i=0;i<int(bed.size());++i) {
        const double t=double(i)/rate;
        const float noise=float(int(rng()%65536)-32768)/32768;
        low+=.07f*(noise-low);
        high+=.33f*(noise-high);
        smoothed+=.33f*(high-smoothed);
        const float air=.012f*(smoothed-low);
        const float word=t<.75 || t>2.65 ? float(.18*std::sin(2*std::numbers::pi*t*214)) : 0;
        const float bump=float(std::sin(std::numbers::pi*std::clamp((t-1.6)/.55,0.,1.)));
        bed[i]=word+air;
        withBreath[i]=word+air*(1+4*bump*bump);
    }
    Settings s;
    s.set(Profile,float(q));
    s.set(Denoise,Enabled,0);
    s.set(DeBreath,Enabled,1);
    s.set(DeBreath,Amount,80);
    const auto floor=attenuation(bed,apply(engine,bed,s,rate,128),rate,.85,1.9);
    const auto intake=attenuation(withBreath,apply(engine,withBreath,s,rate,255),rate,1.6,2.15);
    std::printf("Mode %d constant room %.3f dB, intake over room %.2f dB\n",q,floor,intake);
    REQUIRE(std::abs(floor)<.8 && intake>3.);
}

void exercise(Engine& engine,int rate,int mode,float scale) {
    Settings s;
    s.set(Profile,float(mode));
    s.set(Denoise,Enabled,0);
    s.set(DeBreath,Enabled,1);
    s.set(DeBreath,Amount,80);
    const auto src=scene(rate,scale);
    const auto dst=apply(engine,src,s,rate,127);
    const auto inhale=attenuation(src,dst,rate,.55,1.04);
    const auto consonant=attenuation(src,dst,rate,1.04,1.18);
    const auto onset=attenuation(src,dst,rate,1.18,1.23);
    std::printf("%d mode %d gain %.3f, reduction (dB) intake %.2f fricative %.3f onset %.4f\n",
                rate,mode,scale,inhale,consonant,onset);
    REQUIRE(std::isfinite(inhale) && std::isfinite(consonant) && std::isfinite(onset));
    REQUIRE(inhale>2 && inhale<14);
    REQUIRE(std::abs(consonant)<.5);
    REQUIRE(std::abs(onset)<.05);
    if(rate==48000 && scale==1) {
        REQUIRE(dst==apply(engine,src,s,rate,512));
        s.set(DeBreath,Amount,35);
        const auto light=apply(engine,src,s,rate,64);
        REQUIRE(attenuation(src,light,rate,.55,1.04)<inhale);
        s.set(DeBreath,Bypass,1);
        const auto dry=apply(engine,src,s,rate,93);
        for(size_t i=0;i<src.size();++i) REQUIRE(std::abs(src[i]-dry[i])<2.e-6f);
    }
}
}
int main() {
    auto engine=std::make_unique<Engine>();
    for(int q=0;q<4;++q) roomTone(*engine,q);
    for(auto rate:{44100,48000,88200,96000}) for(int q=0;q<4;++q)
        for(auto scale:{1.f,.25f}) exercise(*engine,rate,q,scale);
}
