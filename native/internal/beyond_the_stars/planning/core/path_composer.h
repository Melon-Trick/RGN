#pragma once

#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <cstddef>

namespace beyond_the_stars::detail {

struct AppendedPathRange {
    std::size_t first{};
    std::size_t last{};
    bool present{};

    [[nodiscard]] explicit operator bool() const noexcept {
        return present;
    }
};

// Losslessly assembles independently planned path segments and explicit links.
// Only exactly equal positions in the same volume share a point; proximity is not identity.
class PathComposer final {
public:
    [[nodiscard]] static AppendedPathRange appendSegment(Path& destination, const Path& segment);
    [[nodiscard]] static std::size_t
    appendConnector(Path& destination, PathPoint point, float additionalCost = 0.0F);
};

} // namespace beyond_the_stars::detail
