#pragma once
#include "Analysis/Advisor.h"
#include "DSP/Transform.h"
#include "Performance/Telemetry.h"
#include "Presets/State.h"
#include <vector>

namespace nv {
class Scope {
public:
    static constexpr int points=440,rows=192,historyMax=720,columnsPerSecond=30;
    using LevelCurve=std::array<float,points>;
    using Column=std::array<std::array<unsigned char,rows>,3>;
    enum class Capture { Idle, Recording, Ready };
    Scope();
    void configure(float rate,const DisplayOptions&);
    void drain(Monitor&,bool pause);
    void beginCapture(const BandEdges& edges);
    void cancelCapture() noexcept;
    const Report& report() const noexcept { return advice_; }
    Capture status() const noexcept { return captureState_; }
    float progress() const noexcept;
    bool interrupted() const noexcept { return interrupted_; }
    const LevelCurve& curve(int i) const noexcept { return level_[i]; }
    const Column& column(int age) const noexcept;
    int count() const noexcept { return columns_; }
    int seconds() const noexcept { return 3<<history_; }
    float logPosition(float hz) const noexcept;
    float frequency(float normalized) const noexcept;
    float minHz() const noexcept { return low_; }
    float maxHz() const noexcept { return high_; }
    int size() const noexcept { return fft_.size(); }
private:
    void transform();
    void append(StereoPoint,bool paused);
    float rate_=0,low_=20,high_=20000;
    int resolution_=-1,zoom_=-1,smoothing_=1,history_=1;
    int next_=0,valid_=0,counter_=0,head_=0,columns_=0;
    bool interrupted_=false;
    std::array<LevelCurve,3> level_;
    std::array<std::vector<float>,4> ring_;
    std::vector<float> work_,window_;
    std::array<std::vector<Complex>,4> spec_;
    std::array<int,points+1> bins_{};
    LevelCurve fraction_{};
    std::vector<Column> columnsData_;
    Transform fft_;
    Capture captureState_=Capture::Idle;
    BandEdges captureEdges_{};
    size_t goal_=0;
    std::vector<float> capture_,captureRight_;
    Report advice_;
};
} // namespace nv
