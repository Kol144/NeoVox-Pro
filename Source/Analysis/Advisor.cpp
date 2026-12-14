#include "Analysis/Advisor.h"
#include "DSP/Common.h"
#include "DSP/Modules/Isolation.h"
#include <numbers>
#include <vector>

namespace nv {
namespace {
float percentile(std::vector<float> v,float quantile) {
    if(v.empty()) return -120;
    size_t i=size_t(quantile*float(v.size()-1));
    std::nth_element(v.begin(),v.begin()+i,v.end());
    return v[i];
}
float tonePower(std::span<const float> v,double rate,double freq) {
    // Hann-windowed Goertzel projection over the full capture. A harmonically
    // rich word is usually much less coherent here than the power grid.
    double q1=0,q2=0, coeff=2*std::cos(2*std::numbers::pi*freq/rate);
    const double inc=2*std::numbers::pi/v.size();
    double cs=1.,sn=0.,a=std::cos(inc),b=std::sin(inc);
    for(float sample:v) {
        const double q=sample*(1.-cs)+coeff*q1-q2;
        q2=q1; q1=q;
        double nc=cs*a-sn*b;
        sn=sn*a+cs*b; cs=nc;
    }
    return float(2*(q1*q1+q2*q2-coeff*q1*q2)/(double(v.size())*v.size()));
}
void inspectMains(Report& r,std::span<const float> x,double rate,float ms) {
    // Decimate for narrow-band analysis by taking block means.
    const int step=std::max(1,int(rate/1200));
    std::vector<float> low(x.size()/step);
    for(size_t i=0;i<low.size();++i) {
        float sum=0;
        for(int j=0;j<step;++j) sum+=x[i*step+j];
        low[i]=sum/step;
    }
    for(float center:{50.f,60.f}) {
        float peak=0,f=0;
        for(int k=-8;k<=8;++k) {
            float hz=center+.125f*k;
            const auto v=tonePower(low,rate/step,hz);
            if(v>peak) { peak=v;f=hz; }
        }
        const float side=.5f*(tonePower(low,rate/step,center-3)+tonePower(low,rate/step,center+3));
        float score=bound((peak/(side+1.e-10f)-3)/10)*smoothStep(std::sqrt(peak/(ms+1e-14f))*10);
        if(score>r.humStrength && peak>1e-9f) { r.humStrength=score; r.humHz=f; }
    }
}
}
bool Report::hasAdvice() const noexcept {
    return std::any_of(suggested.begin(),suggested.end(),[](float v){return v>0;});
}
Settings Report::apply(const Settings& start) const noexcept {
    Settings s=start;
    if(!enough) return s;
    for(auto m:recommended) if(suggested[m]>0) {
        s.set(m,Enabled,1);
        s.set(m,Bypass,0);
        s.set(m,Amount,suggested[m]);
        if(m==DeHum || m==DeClip) s.set(m,Mode,0);
    }
    return s;
}

Report assess(std::span<const float> x,double rate,const BandEdges& edges) {
    Report r;
    r.noiseBands.fill(-120);
    if(!std::isfinite(rate) || rate<1000 || rate>1500000 || x.size()<size_t(rate*.45)) return r;
    x=x.first(std::min(x.size(),size_t(5*rate)));
    float peak=0;
    double sum=0;
    for(float value:x) {
        if(!std::isfinite(value)) return r;
        peak=std::max(peak,std::abs(value)); sum+=value*value;
    }
    float ms=float(sum/x.size());
    if(peak<.00015f || ms<1.e-10f) return r;
    r.enough=true;
    inspectMains(r,x,rate,ms);
    float slope=.002f;
    // Require a genuine digital rail and a distinct approach. Smooth
    // low-frequency crests may differ by only a few 16-bit steps.
    const float tolerance=peak*1.e-6f;
    const float approach=std::max(2.f/32768.f,peak*.00035f);
    for(size_t i=2;i+2<x.size();++i) {
        float jump=x[i]-x[i-1];
        if(std::abs(x[i])>.96f*peak && std::abs(jump)>tolerance &&
           std::abs(x[i]-x[i-2])>approach &&
           std::abs(x[i]-x[i+1])<=tolerance && std::abs(x[i]-x[i+2])<=tolerance)
            ++r.clips;
        if(i>size_t(rate*.01) && std::abs(jump)>std::max(.03f,14.f*slope) && jump*(x[i+1]-x[i])<0 &&
           std::abs(x[i+1]-x[i-1])<.32f*std::abs(jump)) ++r.clicks;
        slope+=.006f*(std::abs(jump)-slope);
    }

    auto g=Geometry::make(rate,1,Quality::Balanced);
    Transform fft;
    fft.prepare(g.length);
    Samples window{};
    Spectrum spec{};
    for(int i=0;i<g.length;++i) window[i]=float(std::sin(std::numbers::pi*(i+.5)/g.length));
    std::vector<float> levels,wind,voicing,flatness;
    std::array<std::vector<float>,6> bands;
    for(size_t offset=0;offset+g.length<=x.size();offset+=g.hop()) {
        const auto* sample=x.data()+offset;
        fft.forward(sample,spec.data(),window.data());
        Pitch pitch;
        pitch.detect(sample,g);
        float power=0,sub=0,logs=0,linear=0;
        int n=0;
        std::array<float,6> totals{};
        for(int k=0;k<g.bins();++k) {
            const float p=std::norm(spec[k])*(k?4.f:2.f)/(g.length*g.length);
            const float hz=k*g.binHz();
            if(hz<120) sub+=p;
            if(hz>300 && hz<6000) { logs+=std::log(p+1.e-15f); linear+=p; ++n; }
            const auto b=std::upper_bound(edges.begin(),edges.end(),hz)-edges.begin();
            totals[size_t(b)]+=p;
            power+=p;
        }
        const float flat=n?std::exp(logs/n)/(linear/n+1.e-13f):0.f;
        const float level=db(std::sqrt(power));
        levels.push_back(std::max(-120.f,level));
        wind.push_back(level>-59?sub/(power+1.e-14f):0);
        flatness.push_back(flat);
        voicing.push_back(level>-60 ? pitch.confidence*(1-bound(flat))*(1-sub/(power+1.e-14f)):0);
        for(int i=0;i<6;++i) bands[i].push_back(std::max(-120.f,db(std::sqrt(totals[i]))));
    }
    if(levels.empty()) { r.enough=false;return r; }
    const float top=percentile(levels,.92f);
    r.noiseDb=percentile(levels,.13f);
    for(int i=0;i<6;++i) r.noiseBands[i]=percentile(bands[i],.13f);
    r.voice=bound(percentile(voicing,.85f)*1.25f);
    r.wind=bound((percentile(wind,.82f)-.27f)*1.65f)*(1-.9f*r.humStrength);
    const auto middle=levels.begin()+levels.size()/2;
    const auto first=percentile(std::vector<float>(levels.begin(),middle),.15f);
    const auto second=percentile(std::vector<float>(middle,levels.end()),.15f);
    r.changeDb=std::abs(first-second);

    // Count decays continuing across several hops after a pronounced drop.
    // They indicate possible room tails, not a measured RT60.
    int trials=0,tails=0;
    for(size_t i=6;i+12<levels.size();++i) {
        if(levels[i]<top-9 || levels[i]-levels[i+4]<5) continue;
        ++trials;
        const float depth=levels[i]-levels[i+12];
        int monotone=0;
        for(size_t k=i+3;k<i+12;k++) monotone+=levels[k+1]<levels[k]+1.6f;
        if(depth>8 && depth<34 && levels[i+12]>r.noiseDb+3 && monotone>=7) ++tails;
        i+=10;
    }
    r.reverb=trials?float(tails)/(trials+1):0;
    const float flat=percentile(flatness,.6f);
    const bool likelyNoise=flat>.23f || r.voice>.22f;
    const float snr=top-r.noiseDb;
    const float evidence=smoothStep((r.noiseDb+71.f)/36.f)*smoothStep((46.f-snr)/34.f);
    if(likelyNoise && evidence>.05f && r.humStrength<.72f && r.wind<.6f)
        r.suggested[Denoise]=std::round(22+55*evidence);
    if(r.humStrength>.34f) r.suggested[DeHum]=std::round(65+29*r.humStrength);
    if(r.wind>.34f) r.suggested[DeWind]=std::round(40+44*r.wind);
    if(r.clips>=2) r.suggested[DeClip]=71;
    if(r.clicks>=2) r.suggested[DeClick]=79;
    if(r.reverb>.46f && r.voice>.28f) r.suggested[DeReverb]=std::round(28+30*r.reverb);
    r.confidence=bound(.23f+.35f*r.voice+.25f*std::max(r.humStrength,r.wind)+.14f*bound(flat*2)
                       +.12f*bound(snr/22)-.2f*bound(r.changeDb/18));
    return r;
}
Report assessStereo(std::span<const float> left,std::span<const float> right,
                    double rate,const BandEdges& edges) {
    if(left.size()!=right.size()) return {};
    Report a=assess(left,rate,edges);
    if(std::equal(left.begin(),left.end(),right.begin())) return a;
    const Report b=assess(right,rate,edges);
    if(!a.enough && !b.enough) return a;
    // Use the stronger evidence of each defect, not the sum of event
    // counts. A click on a centered track appears on both channels.
    auto meanLevel=[](float x,float y) {
        return std::max(-120.f,db(std::hypot(gain(x),gain(y))*.70710678f));
    };
    a.noiseDb=meanLevel(a.noiseDb,b.noiseDb);
    for(size_t i=0;i<a.noiseBands.size();++i)
        a.noiseBands[i]=meanLevel(a.noiseBands[i],b.noiseBands[i]);
    const bool ambiguous=a.humStrength>.34f && b.humStrength>.34f && std::abs(a.humHz-b.humHz)>1;
    if(b.humStrength>a.humStrength) { a.humHz=b.humHz; a.humStrength=b.humStrength; }
    a.clips=std::max(a.clips,b.clips);
    a.clicks=std::max(a.clicks,b.clicks);
    a.voice=std::max(a.voice,b.voice);
    a.wind=std::max(a.wind,b.wind);
    a.reverb=std::max(a.reverb,b.reverb);
    a.changeDb=std::max(a.changeDb,b.changeDb);
    a.confidence=std::max(a.confidence,b.confidence)*(ambiguous?.5f:1.f);
    for(size_t i=0;i<moduleCount;++i) a.suggested[i]=std::max(a.suggested[i],b.suggested[i]);
    a.enough=true;
    return a;
}
} // namespace nv
