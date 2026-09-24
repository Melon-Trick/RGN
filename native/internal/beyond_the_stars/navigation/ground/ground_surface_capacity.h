#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <ground_query.h>
#include <span>

namespace beyond_the_stars::ground::detail {
// Bound materialization storage before sampling the funnel, including action endpoints.
[[nodiscard]] inline std::size_t estimatedSurfacePointCapacity(std::span<const float> straight,
                                                               std::span<const unsigned char> flags,
                                                               int straightCount,
                                                               float cellSize,
                                                               std::size_t maximumPoints) {
    std::size_t result = 1U;
    for (int segment = 1; segment < straightCount && result < maximumPoints; ++segment) {
        const std::size_t from = static_cast<std::size_t>(segment - 1) * 3U;
        const std::size_t to = static_cast<std::size_t>(segment) * 3U;
        const float differenceX = straight[to] - straight[from];
        const float differenceZ = straight[to + 2U] - straight[from + 2U];
        const float horizontalLength =
            std::sqrt(differenceX * differenceX + differenceZ * differenceZ);
        std::size_t additions = static_cast<std::size_t>(
            std::max(1, static_cast<int>(std::ceil(horizontalLength / cellSize))));
        if ((flags[static_cast<std::size_t>(segment - 1)]
             & BTS_GROUND_QUERY_STRAIGHTPATH_OFFMESH_CONNECTION)
            != 0)
            additions += 2U;
        result += std::min(additions, maximumPoints - result);
    }
    return result;
}
} // namespace beyond_the_stars::ground::detail
