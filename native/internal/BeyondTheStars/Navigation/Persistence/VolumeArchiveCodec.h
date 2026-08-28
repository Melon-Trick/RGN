#pragma once

#include <BeyondTheStars/Navigation/NavigationData.h>

namespace beyond_the_stars::detail {

class VolumeArchiveCodec final {
public:
    [[nodiscard]] static bool write(
        const Volume& volume, std::ostream& output);
    [[nodiscard]] static BuildResult read(
        std::istream& input, const SerializationLimits& limits);
};

} // namespace beyond_the_stars::detail
