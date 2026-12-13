#pragma once
#include "Plugin/Parameters.h"
namespace nv {
struct FactoryPreset {
    std::string_view name;
    Settings sound;
};
const std::array<FactoryPreset,16>& factory() noexcept;
int findPreset(const Settings&) noexcept;
} // namespace nv
