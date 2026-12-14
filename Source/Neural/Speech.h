#pragma once
#include "Neural/Dfn.h"
#include "Neural/FastMask.h"

namespace nv {
class DeepStream {
    Dfn model_;
    Dfn::Output output_;
    std::array<float,32> mean_{};
    std::array<float,96> unit_{};
    using Slice=std::array<Complex,481>;
    std::array<Slice,5> frames_{};
    int cursor_=0;
public:
    void reset() noexcept;
    bool valid() const noexcept { return model_.valid(); }
    bool infer(const Spectrum& in,const Geometry& g,Spectrum& result,float& snr) noexcept;
};

class Speech {
    DeepStream mid_,second_;
    FastMask fast_;
    Spectrum alternate_{};
    int context_=0;
public:
    Spectrum gains{};
    float voice=0;
    void prepare(const Geometry& g) noexcept;
    void reset() noexcept;
    bool valid() const noexcept { return mid_.valid(); }
    bool process(const Spectrum&,const Spectrum* other,const Geometry&) noexcept;
    void suspend() noexcept;
    // The full model estimates the frame two hops behind its input.
    bool ready() const noexcept { return context_==3; }
};
} // namespace nv
