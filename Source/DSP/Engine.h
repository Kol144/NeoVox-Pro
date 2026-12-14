#pragma once
#include "DSP/Chain.h"
#include <memory>

namespace nv {
class Engine {
public:
    Engine();
    ~Engine();
    Engine(const Engine&)=delete;
    Engine& operator=(const Engine&)=delete;
    static bool validRate(double sampleRate) noexcept;
    void prepare(double sampleRate,int channels,Quality quality);
    void reset() noexcept;
    int latency() const noexcept;
    // Owned DSP storage, including the sample queue. Excludes allocator overhead,
    // host/GUI objects, stack and the shared read-only model.
    std::size_t storageBytes() const noexcept;
    const Geometry& geometry() const noexcept;
    // May alias input and output. A null channel input represents silence.
    // Always deliver exactly count samples without retaining host pointers.
    template<class T>
    void process(const T* const* src,T* const* dst,int count,const Settings& s,
                 const T* reference=nullptr,const T* secondReference=nullptr,bool measure=true) noexcept;
    Telemetry meters;
private:
    struct State;
    std::unique_ptr<State> state_;
};
} // namespace nv
