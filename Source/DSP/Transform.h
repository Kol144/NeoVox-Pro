#pragma once
#include <array>
#include <complex>
#include <vector>

namespace nv {
using Complex = std::complex<float>;
// Mixed-radix FFT with a precomputed digit permutation. Supports host-native
// 20 ms frames (including 882 at 44.1 kHz) without resampling the audio.
class Transform {
public:
    void prepare(int length);
    int size() const noexcept { return length_; }
    int bins() const noexcept { return length_/2+1; }
    void forward(const float* in, Complex* out, const float* window=nullptr) noexcept;
    void inverse(const Complex* in, float* out) noexcept;
    static bool supported(int n) noexcept;
    std::size_t heapBytes() const noexcept {
        return sizeof(Complex)*(data_.capacity()+twiddle_.capacity())+sizeof(int)*permute_.capacity()
             + sizeof(Stage)*stages_.capacity();
    }
private:
    struct Stage { int radix=0, size=0; std::array<Complex,49> roots{}; };
    int length_{};
    std::vector<Complex> data_, twiddle_;
    std::vector<int> permute_;
    std::vector<Stage> stages_;
    void run() noexcept;
    template<int R> void stage(const Stage&) noexcept;
};
} // namespace nv
