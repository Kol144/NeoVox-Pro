#include "Neural/Speech.h"
#include <numeric>
#include <span>

namespace nv {
namespace {
// 32 ERB groups over 0..24 kHz. At all four primary rates the native analysis
// is exactly 50 Hz/bin. Higher rates retain the additional host audio bins.
constexpr std::array<int,32> widths{2,2,2,2,2,2,2,2,2,2,2,2,2,5,5,7,7,8,10,12,13,15,18,20,24,28,31,37,42,50,56,67};
static_assert(std::accumulate(widths.begin(),widths.end(),0)==481);
Complex at(std::span<const Complex> a,float pos) noexcept {
    const int count=int(a.size());
    const int index=int(pos);
    if(index>=count-1) return a[count-1];
    if(index<0) return {};
    return a[index]+(a[index+1]-a[index])*(pos-index);
}
}
void DeepStream::reset() noexcept {
    cursor_=0;
    for(int i=0;i<32;++i) mean_[i]=-60.f-30.f*i/31;
    for(int i=0;i<96;++i) unit_[i]=.001f-.0009f*i/95;
    for(auto& f:frames_) f.fill({});
    model_.reset();
}

bool DeepStream::begin(const Spectrum& in,const Geometry& g) noexcept {
    auto& newest=frames_[cursor_];
    const float bin=g.binHz();
    for(int i=0;i<=480;++i) {
        const float pos=i*50.f/bin;
        newest[i]=pos>g.bins()-1 ? Complex{} : at(std::span(in).first(g.bins()),pos)/float(g.length);
    }
    Dfn::ErbBands erb;
    Dfn::Features features;
    int start=0;
    for(int i=0;i<32;++i) {
        float p=0;
        for(int k=0;k<widths[i];++k) p+=std::norm(newest[start++]);
        const float dbValue=10*std::log10(p/widths[i]+1.e-10f);
        mean_[i]=mean_[i]*.99f+dbValue*.01f;
        erb[i]=(dbValue-mean_[i])/40;
    }
    for(int i=0;i<96;++i) {
        unit_[i]=unit_[i]*.99f+std::abs(newest[i])*.01f;
        const float norm=1.f/std::sqrt(std::max(unit_[i],1.e-18f));
        features[i]=newest[i].real()*norm;
        features[i+96]=newest[i].imag()*norm;
    }
    return model_.beginFrame(erb,features);
}
bool DeepStream::finish(const Geometry& g,Spectrum& result) noexcept {
    if(!model_.finishFrame(output_)) return false;
    Slice ratio;
    int k=0;
    for(int b=0;b<32;++b)
        for(int i=0;i<widths[b];++i) ratio[k++]=Complex(output_.mask[b],0);
    // Convert the five-tap estimate into a bounded complex transfer for the
    // aligned (two-hop old) frame. This links L/R and preserves changes made
    // by earlier modules in the user chain instead of replacing their output.
    const auto& center=frames_[(cursor_+3)%5];
    for(int f=0;f<96;++f) {
        Complex target{};
        for(int t=0;t<5;++t) {
            const float* p=output_.filter.data()+f*10+2*t;
            target+=frames_[(cursor_+1+t)%5][f]*Complex(p[0],p[1]);
        }
        const float mag2=std::norm(center[f]);
        Complex v=target*std::conj(center[f])/(mag2+1.e-15f);
        const float maxGain=g.quality==Quality::Ultra ? 2.f : 1.25f;
        const float amp=std::abs(v);
        if(amp>maxGain) v*=maxGain/amp;
        ratio[f]=v;
    }
    for(int i=0;i<g.bins();++i) result[i]=at(ratio,i*g.binHz()/50.f);
    cursor_=(cursor_+1)%5;
    return true;
}
void Speech::prepare(const Geometry& g) noexcept {
    fast_.prepare(g);
    reset();
}
void Speech::reset() noexcept {
    context_=shareSlot_=0;
    voice=0;
    fast_.reset();
    mid_.reset();
    second_.reset();
    gains.fill({1,0});
}
void Speech::suspend() noexcept {
    if(context_!=0) reset();
}
bool Speech::step(int phase,const Spectra& guide,const Geometry& g) noexcept {
    if(!g.deep()) {
        context_=3;
        voice=fast_.infer(guide[0],g,gains);
        return true;
    }
    const int ch=phase/3;
    auto& stream=ch?second_:mid_;
    switch(phase%3) {
        case 0:
            if(stream.begin(guide[ch],g)) return true;
            reset();
            return false;
        case 1:
            stream.mask();
            return true;
        default:
            if(!stream.finish(g,ch?alternate_:gains)) { reset();return false; }
    }
    if(phase+1<g.networkPhases()) return true;
    context_=std::min(3,context_+1);
    float snr=mid_.output_.localSnr;
    if(ch) {
        snr=std::max(snr,second_.output_.localSnr);
        auto& delayed=rightShare_[shareSlot_];
        for(int i=0;i<g.bins();++i) {
            const float left=std::norm(guide[0][i]),right=std::norm(guide[1][i]);
            const float w=delayed[i];
            delayed[i]=left+right>1.e-18f?right/(left+right):.5f;
            // Each slot is populated before ready() is true.
            gains[i]=gains[i]*(1-w)+alternate_[i]*w;
        }
        shareSlot_^=1;
    }
    voice=smoothStep((snr+10)/23);
    return true;
}
} // namespace nv
