#pragma once

#include <rgn/world/volume/volume.h>

namespace rgn::detail {

class VolumeArchiveCodec final {
public:
    [[nodiscard]] static bool write(const Volume& volume, std::ostream& output);
    [[nodiscard]] static BuildResult read(std::istream& input, const VolumeArchiveLimits& limits);
};

} // namespace rgn::detail
