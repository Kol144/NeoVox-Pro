#pragma once
#include "Plugin/Parameters.h"
#include <atomic>
#include <array>
#include <cstdint>
#include <cmath>
#include <memory>

namespace nv {
static_assert(std::atomic<float>::is_always_lock_free && std::atomic<uint32_t>::is_always_lock_free);
// The dry and wet signals share the same sample index. A two-value
// initializer denotes a mono source. Preserve actual channels through to
// the consumer so that an inverted channel cannot erase the spectrum.
struct StereoPoint { float input=0,output=0,rightInput=input,rightOutput=output; };
// Exactly one producer (audio) and one consumer (editor). Data is never
// overwritten while the editor reads it. Dropping graphics cannot stall sound.
class Monitor {
    static constexpr uint32_t mask = (1u<<16)-1;
    using Storage=std::array<StereoPoint,mask+1>;
    // Never place a megabyte on a host thread's stack.
    std::unique_ptr<Storage> data_=std::make_unique<Storage>();
    alignas(64) std::atomic<uint32_t> write_{},read_{};
public:
    static constexpr std::size_t heapBytes=sizeof(Storage);
    std::atomic<bool> enabled{};
    std::atomic<uint32_t> drops{};
    void push(StereoPoint p) noexcept {
        const auto w=write_.load(std::memory_order_relaxed);
        if (((w+1)&mask)==read_.load(std::memory_order_acquire)) {
            drops.fetch_add(1,std::memory_order_relaxed);
            return;
        }
        (*data_)[w]=p;
        write_.store((w+1)&mask,std::memory_order_release);
    }
    uint32_t available() const noexcept {
        return (write_.load(std::memory_order_acquire)-read_.load(std::memory_order_relaxed))&mask;
    }
    StereoPoint pop() noexcept {
        const auto r=read_.load(std::memory_order_relaxed);
        StereoPoint p=(*data_)[r];
        read_.store((r+1)&mask,std::memory_order_release);
        return p;
    }
    void discard() noexcept { read_.store(write_.load(std::memory_order_acquire),std::memory_order_release); }
};

struct Telemetry {
    Monitor monitor;
    std::atomic<float> inputPeak{},outputPeak{},load{},blockMs{},sampleRate{44100.f};
    std::atomic<int> block{},latency{},quality{1};
    std::array<std::atomic<float>, moduleCount> activity{};
    std::array<std::atomic<float>, 6> reduction{};
    std::atomic<float> humHz{},voice{};
    std::atomic<bool> sidechain{}, modelOk{true};
    std::atomic<uint32_t> faults{},neuralFrames{},engineBytes{};
    // One measurement for the whole DAW block, even if automation divides
    // it into many sub-blocks. The display is a utilization of time budget.
    void measure(int samples,float ms) noexcept {
        if(samples<=0) return;
        float rate=sampleRate.load(std::memory_order_relaxed);
        block.store(samples,std::memory_order_relaxed);
        blockMs.store(ms,std::memory_order_relaxed);
        const float fraction=ms*rate/(10.f*samples);
        const auto old=load.load(std::memory_order_relaxed);
        load.store(fraction+(old-fraction)*std::exp(-1000.f*samples/(rate*300.f)),std::memory_order_relaxed);
    }
};
} // namespace nv
