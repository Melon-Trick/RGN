#pragma once
#include <algorithm>
#include <limits>
namespace beyond_the_stars::motion_detail {
/// Reserve for float world-coordinate subtraction and swept-body comparisons.
inline float separationRoundingMargin(float firstMagnitude, float secondMagnitude) noexcept {
    return 32.F * std::numeric_limits<float>::epsilon()
           * std::max({1.F, firstMagnitude, secondMagnitude});
}
} // namespace beyond_the_stars::motion_detail
