#pragma once
#include <rgn/navigation/ground/ground_navigation_provider.h>

#include <algorithm>
#include <array>

namespace rgn::ground::detail {
[[nodiscard]] inline std::array<float, 3> projectionExtents(const GroundBuildSettings& settings) {
    const auto horizontal = std::max(
        {settings.agentRadius * 4.F, settings.cellSize * 8.F, settings.maximumClimb * 2.F});
    const auto vertical = std::max(settings.agentHeight * 2.F, settings.maximumClimb * 2.F);
    return {horizontal, vertical, horizontal};
}
} // namespace rgn::ground::detail
