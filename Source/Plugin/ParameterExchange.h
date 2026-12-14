#pragma once
#include "Plugin/Parameters.h"
#include <atomic>
#include <bit>

namespace nv {
// Single VST controller writer, single audio processor. Each controller edit
// gets a new revision, even if it restores the same float (A -> B -> A).
// The audio thread may publish its automation points only against the exact
// revision it saw at the beginning of this block. It never waits or retries.
class ParameterExchange {
    using Word=std::uint64_t;
    static_assert(std::atomic<Word>::is_always_lock_free);
    static_assert(std::atomic<std::uint32_t>::is_always_lock_free);
    static constexpr Word pack(std::uint32_t revision,float v) noexcept {
        return (Word(revision)<<32) | std::bit_cast<std::uint32_t>(v);
    }
    static constexpr float unpack(Word v) noexcept {
        return std::bit_cast<float>(std::uint32_t(v));
    }
    std::array<std::atomic<Word>,numParams> values_{};
    std::atomic<std::uint32_t> generation_{};
    std::uint32_t revision_=0; // controller only
    std::array<Word,numParams> block_{}; // audio only
    bool ready_=false;
public:
    ParameterExchange() noexcept { replace(Settings{}); }

    float read(int p) const noexcept {
        return unpack(values_[p].load(std::memory_order_acquire));
    }
    float edit(int p,float v) noexcept {
        return unpack(values_[p].exchange(pack(++revision_,v),std::memory_order_acq_rel));
    }
    void replace(const Settings& s) noexcept {
        generation_.fetch_add(1,std::memory_order_acq_rel);
        ++revision_;
        for(int p=0;p<numParams;++p)
            values_[p].store(pack(revision_,s[p]),std::memory_order_release);
        generation_.fetch_add(1,std::memory_order_release);
    }

    // An overlapping bank swap leaves the previous complete bank in use.
    bool beginBlock(Settings& sound) noexcept {
        ready_=false;
        const auto g=generation_.load(std::memory_order_acquire);
        if(g&1) return false;
        for(int p=0;p<numParams;++p)
            block_[p]=values_[p].load(std::memory_order_acquire);
        if(generation_.load(std::memory_order_acquire)!=g) return false;
        for(int p=0;p<numParams;++p) sound.values[p]=unpack(block_[p]);
        ready_=true;
        return true;
    }
    bool automate(int p,float v) noexcept {
        if(!ready_) return false;
        auto expected=block_[p];
        const auto next=pack(std::uint32_t(expected>>32),v);
        if(!values_[p].compare_exchange_strong(expected,next,std::memory_order_release,
                                               std::memory_order_relaxed)) return false;
        block_[p]=next;
        return true;
    }
};
} // namespace nv
