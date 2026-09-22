#pragma once

#include <algorithm>
#include <cmath>

namespace beyond_the_stars::motion_detail {
/// Finite-time arrival law: unlike v proportional to d, d^(2/3) does not approach
/// an exact endpoint asymptotically. Ideal acceleration tends to zero and jerk stays finite;
/// the controller still enforces the configured discrete dynamics and collision bounds.
inline float arrivalSpeedScale(float remainingDistance, float slowdownDistance) noexcept {
    return std::pow(std::clamp(remainingDistance / slowdownDistance, 0.F, 1.F), 2.F / 3.F);
}
} // namespace beyond_the_stars::motion_detail
