#include "DSP/Modules/Hum.h"
#include <numbers>

namespace nv {
namespace { constexpr double tau=2*std::numbers::pi; }
void Hum::Tracker::analyse(const Stereo& x,const Geometry& g,double hz,float rms) noexcept {
    const auto turn=std::polar(1.,-tau*hz/g.rate);
    std::array<std::complex<double>,2> sum{};
    for(int i=0;i<g.hop();++i) {
        for(int ch=0;ch<g.channels;++ch) sum[ch]+=phase*double(x[ch][i]);
        phase*=turn;
    }
    const double a=std::exp(-g.hopMs()/135.);
    // Sum channel powers and phase increments, never the waveforms. The
    // estimate is shared, even for one-sided or opposite-polarity hum.
    std::complex<double> increment{};
    double power=0;
    for(int ch=0;ch<g.channels;++ch) {
        const auto prev=amplitude[ch];
        amplitude[ch]=a*prev+(1.-a)*sum[ch]/double(g.hop());
        power+=std::norm(amplitude[ch]);
        increment+=amplitude[ch]*std::conj(prev);
    }
    strength=float(std::sqrt(2*power/g.channels))/(rms+.00001f);
    if(strength>.03f && std::abs(increment)>1.e-14) {
        float change=float(std::arg(increment)*1000./(tau*g.hopMs()));
        offset=follow(offset,std::clamp(change,-2.f,2.f),270,g.hopMs());
    }
}

void Hum::process(Stereo& x,const Geometry& g,const Settings& s) noexcept {
    const int mode=int(s.get(DeHum,Mode));
    if(lastMode_!=mode) { reset(); lastMode_=mode; }
    float sum=1e-12f;
    for(int ch=0;ch<g.channels;++ch)
        for(int i=0;i<g.hop();++i) sum+=x[ch][i]*x[ch][i];
    sum/=g.channels;
    meanPower_=follow(meanPower_,sum/g.hop(),155,g.hopMs());
    const float rms=std::sqrt(std::max(meanPower_,sum/g.hop()*.35f));
    float hz=s.get(DeHum,Frequency);
    float target=1;
    if(mode==0) {
        hz50_.analyse(x,g,50,rms);
        hz60_.analyse(x,g,60,rms);
        const bool at60=hz60_.strength>hz50_.strength*(frequency_>55?.82f:1.15f);
        const auto& t=at60?hz60_:hz50_;
        hz=(at60 ? 60.f : 50.f)+std::clamp(t.offset,-1.7f,1.7f);
        target=smoothStep((t.strength-.043f)*11.f);
    } else if(mode<=2) hz=mode==1?50.f:60.f;
    if (std::abs(hz-frequency_)>4) {
        filters_={}; strength_={}; frequency_=hz;
    }
    frequency_=follow(frequency_,hz,140,g.hopMs());
    confidence_=follow(confidence_,target,target>confidence_ ? 45.f : 270.f,g.hopMs());
    const int count=int(s.get(DeHum,Harmonics));
    const double width=s.get(DeHum,Bandwidth);
    const double radius=std::exp(-std::numbers::pi*width/g.rate);
    const float mixAmount=s.mix(DeHum)*confidence_;
    for(int k=0;k<count;++k) {
        double angle=tau*frequency_*(k+1)/g.rate;
        if(angle>=std::numbers::pi) break;
        // A unit-circle zero pair with a narrow, adjustable pole pair.
        const double a1=-2*radius*std::cos(angle), a2=radius*radius;
        const double b0=(1+radius)*.5, b1=-2*b0*std::cos(angle);
        float weight=k==0?1.f:std::max(.15f,strength_[k]);
        float rejected=0;
        for(int ch=0;ch<g.channels;++ch) {
            auto state=filters_[ch][k];
            for(int i=0;i<g.length;++i) {
                double v=x[ch][i], y=b0*v+state.s1;
                state.s1=b1*v-a1*y+state.s2;
                state.s2=b0*v-a2*y;
                if(i==g.hop()-1) filters_[ch][k]=state;
                float diff=float(v-y);
                if(i<g.hop()) rejected+=diff*diff;
                x[ch][i]-=diff*mixAmount*weight;
            }
        }
        // Select harmonics that actually carry persistent energy.
        float ratio=std::sqrt(rejected/(g.channels*g.hop()))/(rms+.00001f);
        strength_[k]=follow(strength_[k],bound((ratio-.012f)*14),85,g.hopMs());
    }
}
} // namespace nv
