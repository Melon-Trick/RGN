#pragma once

#include <numbers>

namespace beyond_the_stars::math {

/// The ratio of a circle's circumference to its diameter as a single-precision value.
inline constexpr float pi = std::numbers::pi_v<float>;

/// Half a turn in radians.
inline constexpr float halfPi = pi / 2.0F;

/// One complete turn in radians.
inline constexpr float tau = 2.0F * pi;

/// Converts an angle expressed in degrees to radians without runtime overhead.
[[nodiscard]] constexpr float radians(const float degrees) noexcept {
    return degrees * (pi / 180.0F);
}

} // namespace beyond_the_stars::math
