#pragma once
#include "Neural/Model.h"
#include <array>

namespace nv {
// Single-stream inference for the three DeepFilterNet3 graphs. State belongs
// to one channel analysis path, coefficients and SIMD code are shared.
class Dfn final {
public:
    using ErbBands=std::array<float,32>;
    using Features=std::array<float,192>;
    struct Output {
        ErbBands mask{};
        std::array<float,960> filter{}; // frequency, then 5 complex taps
        float localSnr{};
    };
    explicit Dfn(bool baseline=false) noexcept;
    bool valid() const noexcept { return w_!=nullptr; }
    void reset() noexcept;
    bool infer(const ErbBands& erb,const Features& realImag,Output& out) noexcept;
private:
    // Only the streaming driver may split one recurrent update. The public
    // synchronous path and staged path use exactly the same operations.
    friend class DeepStream;
    bool beginFrame(const ErbBands&,const Features&) noexcept;
    bool finishFrame(Output&) noexcept;
    using Hidden=std::array<float,256>;
    using Embedding=std::array<float,512>;
    using FeatureMap=std::array<float,6144>;
    const float* w_;
    Matrix gemv_;
    std::array<Hidden,5> states_{};
    std::array<ErbBands,3> erbs_{};
    std::array<Features,3> fft_{};
    std::array<FeatureMap,5> c0_{};
    int frame_=0;
    std::array<float,32*64> e0_{},workA_{},workB_{};
    std::array<float,16*64> e1_{};
    Embedding e2_{},e3_{},embedding_{};
    std::array<float,48*64> c1_{};
    void gru(const float* x,int index,size_t w,size_t r,size_t b) noexcept;
    void grouped(const float* x,float* y,int groups,int rows,int cols,size_t offset,bool relu=true) noexcept;
    template<int step> void conv(const float* x,float* y,int bins,size_t filter,size_t kernel,size_t bias) noexcept;
    void encode() noexcept;
    void decodeErb(ErbBands& mask) noexcept;
    void decodeFilter(float* taps) noexcept;
};
} // namespace nv
