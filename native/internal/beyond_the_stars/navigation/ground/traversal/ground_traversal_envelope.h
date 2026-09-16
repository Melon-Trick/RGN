#pragma once

#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>

#include <cmath>
#include <span>

namespace beyond_the_stars::ground {

// Kernel coordinates are Y-up. Raster resolution must not enlarge physical capabilities.
[[nodiscard]] inline bool withinTraversalEnvelope(std::span<const float, 3> start,
                                                  std::span<const float, 3> end,
                                                  const GroundBuildSettings& settings) noexcept {
    const float heightChange = end[1] - start[1];
    const float maximumVerticalDistance =
        heightChange < 0 ? settings.maximumFallDistance : settings.maximumJumpRise;
    return std::hypot(end[0] - start[0], end[2] - start[2]) <= settings.maximumJumpDistance
           && std::abs(heightChange) <= maximumVerticalDistance;
}

} // namespace beyond_the_stars::ground
