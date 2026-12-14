#include "Analysis/Scope.h"
#include "DSP/Common.h"
#include <algorithm>
#include <numbers>

namespace nv {
Scope::Scope():columnsData_(historyMax) {
    configure(44100,DisplayOptions{});
}
void Scope::configure(float rate,const DisplayOptions& p) {
    const int zoom=std::clamp(p.zoom,0,2);
    const int resolution=std::clamp(p.resolution,0,3);
    const float sr=std::isfinite(rate)?std::clamp(rate,1000.f,1500000.f):44100.f;
    smoothing_=std::clamp(p.smoothing,0,3);
    history_=std::clamp(p.history,0,3);
    if(resolution_==resolution && rate_==sr && zoom_==zoom) return;
    if(rate_!=sr) cancelCapture();
    rate_=sr;
    resolution_=resolution;
    zoom_=zoom;
    low_=zoom==1?60:20;
    high_=std::min(.5f*rate_,zoom==1?8000.f:(zoom==2?2000.f:20000.f));
    const int n=1024<<resolution_;
    fft_.prepare(n);
    for(auto& channel:ring_) channel.assign(n,0.f);
    work_.resize(n);
    window_.resize(n);
    for(int i=0;i<n;++i) window_[i]=float(1-std::cos(2*std::numbers::pi*i/n))/n*2.f;
    for(auto& s:spec_) s.resize(fft_.bins());
    for(int i=0;i<=points;++i) {
        const float k=frequency(float(i)/points)*n/rate_;
        bins_[i]=std::clamp(int(std::ceil(k)),1,fft_.bins()-1);
        if(i<points) {
            const float center=frequency((i+.5f)/points)*n/rate_;
            fraction_[i]=bound(center-(bins_[i]-1));
        }
    }
    for(auto& curve:level_) curve.fill(-120);
    columns_=head_=valid_=counter_=next_=0;
}
float Scope::logPosition(float hz) const noexcept {
    return std::log(std::max(hz,1.f)/low_)/std::log(high_/low_);
}
float Scope::frequency(float normalized) const noexcept { return low_*std::pow(high_/low_,normalized); }
const Scope::Column& Scope::column(int age) const noexcept {
    return columnsData_[(head_-1-std::clamp(age,0,historyMax-1)+historyMax)%historyMax];
}
void Scope::transform() {
    const int n=fft_.size();
    const bool mono=ring_[0]==ring_[2] && ring_[1]==ring_[3];
    for(int channel=0;channel<(mono?2:4);++channel) {
        const auto& ring=ring_[channel];
        std::copy(ring.begin()+next_,ring.end(),work_.begin());
        std::copy(ring.begin(),ring.begin()+next_,work_.begin()+(n-next_));
        fft_.forward(work_.data(),spec_[channel].data(),window_.data());
    }
    // Mean channel power keeps a duplicated mono signal at the same dBFS.
    // Difference is the spectrum of (input-output), including its phase.
    auto magnitudeSquared=[&](int curve,int i) {
        if(curve==2) {
            const float left=std::norm(spec_[0][i]-spec_[1][i]);
            return mono?left:.5f*(left+std::norm(spec_[2][i]-spec_[3][i]));
        }
        const float left=std::norm(spec_[curve][i]);
        return mono?left:.5f*(left+std::norm(spec_[curve+2][i]));
    };
    constexpr float inertia[]={0,.45f,.73f,.9f};
    Column& column=columnsData_[head_];
    for(int channel=0;channel<3;++channel) {
        std::array<float,points> now;
        for(int p=0;p<points;++p) {
            float power=0;
            // Peak-preserving decimation where a display interval contains
            // FFT bins. Else interpolate power between the two adjacent bins.
            const int start=bins_[p],end=bins_[p+1];
            if(start==end)
                power=mix(magnitudeSquared(channel,start-1),magnitudeSquared(channel,start),fraction_[p]);
            else for(int j=start;j<end;++j) power=std::max(power,magnitudeSquared(channel,j));
            const float current=std::max(-120.f,10*std::log10(power+1.e-16f));
            now[p]=current;
            auto& prev=level_[channel][p];
            float memory=columns_?inertia[smoothing_]:0.f;
            if(current>prev) memory*=.35f;
            prev=mix(current,prev,memory);
        }
        for(int row=0;row<rows;++row) {
            float maxDb=-120;
            for(int p=row*points/rows;p<(row+1)*points/rows;++p) maxDb=std::max(maxDb,now[p]);
            column[channel][row]=static_cast<unsigned char>(std::lround(255*bound((maxDb+96)/96)));
        }
    }
    head_=(head_+1)%historyMax;
    columns_=std::min(historyMax,columns_+1);
}
void Scope::append(StereoPoint p,bool paused) {
    if(captureState_==Capture::Recording) {
        capture_.push_back(p.input);
        captureRight_.push_back(p.rightInput);
        if(capture_.size()==goal_) {
            advice_=assessStereo(capture_,captureRight_,rate_,captureEdges_);
            if(interrupted_) advice_.confidence*=.5f;
            captureState_=Capture::Ready;
            capture_.clear();
            captureRight_.clear();
        }
    }
    if(paused) { valid_=counter_=0; return; }
    ring_[0][next_]=p.input;
    ring_[1][next_]=p.output;
    ring_[2][next_]=p.rightInput;
    ring_[3][next_]=p.rightOutput;
    next_=(next_+1)%fft_.size();
    valid_=std::min(valid_+1,fft_.size());
    if(++counter_>=int(std::lround(rate_/columnsPerSecond))) {
        counter_=0;
        if(valid_==fft_.size()) transform();
    }
}
void Scope::drain(Monitor& monitor,bool paused) {
    const bool lost=monitor.drops.exchange(0)>0;
    if(lost && captureState_==Capture::Recording) interrupted_=true;
    auto count=monitor.available();
    while(count--) append(monitor.pop(),paused);
    // Do not transform a frame straddling a discontinuity in the UI queue.
    if(lost) valid_=counter_=0;
}
void Scope::beginCapture(const BandEdges& edges) {
    goal_=size_t(rate_*4);
    capture_.clear();
    capture_.reserve(goal_);
    captureRight_.clear();
    captureRight_.reserve(goal_);
    captureEdges_=edges;
    captureState_=Capture::Recording;
    interrupted_=false;
}
void Scope::cancelCapture() noexcept {
    capture_.clear();
    captureRight_.clear();
    captureState_=Capture::Idle;
    interrupted_=false;
}
float Scope::progress() const noexcept {
    if(captureState_==Capture::Ready) return 1;
    return goal_?float(capture_.size())/float(goal_):0;
}
} // namespace nv
