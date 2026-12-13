#pragma once
#include <cstddef>
namespace nv {
// Obtained once outside the callback. All instances share the read-only segment.
const float* modelData() noexcept;
using Matrix = void (*)(const float* input, const float* weights, float* sum, int rows, int columns) noexcept;
Matrix selectMatrix(bool baseline=false) noexcept;
bool hasAVX2() noexcept;
} // namespace nv
