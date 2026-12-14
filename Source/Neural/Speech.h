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
private:
    friend class Speech;
    bool begin(const Spectrum&,const Geometry&) noexcept;
    void mask() noexcept { model_.decodeErb(output_.mask); }
    bool finish(const Geometry&,Spectrum&) noexcept;
};

class Speech {
    DeepStream mid_,second_;
    FastMask fast_;
    Spectrum alternate_{};
    // DFN3 predicts the signal two hops before its newest observation.
    // Energy weights for the linked stereo mask must follow the same clock.
    std::array<Curve,2> rightShare_{};
    int shareSlot_=0,context_=0;
public:
    Spectrum gains{};
    float voice=0;
    void prepare(const Geometry& g) noexcept;
    void reset() noexcept;
    bool valid() const noexcept { return mid_.valid(); }
    // Execute consecutive phases for a single aligned guide. A mono
    // prediction takes three phases, independent L/R predictions take six.
    bool step(int phase,const Spectra& guide,const Geometry&) noexcept;
    void suspend() noexcept;
    // The full model estimates the frame two hops behind its input.
    bool ready() const noexcept { return context_==3; }
};
} // namespace nv
