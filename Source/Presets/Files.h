#pragma once
#include "Presets/State.h"
#include <filesystem>
#include <vector>

namespace nv {
class Files {
public:
    using Path=std::filesystem::path;
    static constexpr std::size_t maxSlots=256;
    explicit Files(Path root):root_(std::move(root)) {}
    static bool validName(const Path& stem);
    static bool read(const Path& file,Session&,bool preset=true);
    static bool write(const Path& file,const Session&,bool replace=false,bool preset=true);
    bool save(const Path& stem,const Settings& sound) const;
    bool load(const Path& stem,Settings& sound) const;
    bool rename(const Path& oldStem,const Path& newStem) const;
    bool erase(const Path& stem) const;
    std::vector<Path> list() const;
    DisplayOptions readPreferences() const;
    bool savePreferences(const DisplayOptions&) const;
private:
    Path file(const Path& stem) const { return root_/"Presets"/(Path(stem)+=".nvx"); }
    Path root_;
};
} // namespace nv
