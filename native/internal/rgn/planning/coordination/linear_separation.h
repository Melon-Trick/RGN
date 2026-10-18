#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace rgn::coordination_detail {
/// Certificate for two closed axis intervals, expanded by the caller's complete
/// required separation (body radii plus numeric reserves). Positive proves separation;
/// false proves nothing. Shared by forecast envelopes and stationary chord bounds.
/// O(1) double subtractions/comparisons and O(1) local storage, no allocation/callback.
/// Bounds capture, other axes, primitive tests and caller work accounting stay separate.
/// Preserve subtraction order from the original forecast certificate; no new epsilon.
[[nodiscard]] inline bool separatedAxisIntervals(double firstMinimum,
                                                 double firstMaximum,
                                                 double secondMinimum,
                                                 double secondMaximum,
                                                 double required) noexcept {
    return firstMinimum - secondMaximum > required || secondMinimum - firstMaximum > required;
}
// Approximate double-precision displacement for witness-time estimates and
// candidate-time probes. This is not a spatial collision certificate; that
// decision belongs to the primitive-input timed separation predicate.
struct LinearSeparation {
    std::array<double, 3> first{}, last{};
    double lengthSquared{}, dotProduct{}, initialSquared{};
    LinearSeparation(const std::array<double, 3>& p,
                     const std::array<double, 3>& q,
                     const std::array<double, 3>& r,
                     const std::array<double, 3>& s) {
        for (std::size_t axis = 0; axis < 3; ++axis) {
            first[axis] = p[axis] - q[axis];
            last[axis] = r[axis] - s[axis];
            const double delta = last[axis] - first[axis];
            lengthSquared += delta * delta;
            dotProduct += first[axis] * delta;
            initialSquared += first[axis] * first[axis];
        }
    }
    [[nodiscard]] double closestFraction() const {
        return lengthSquared > 0 ? std::clamp(-dotProduct / lengthSquared, 0., 1.) : 0;
    }
    [[nodiscard]] double closestSquared() const {
        const double fraction = closestFraction();
        double result{};
        for (std::size_t axis = 0; axis < 3; ++axis) {
            const double offset = std::lerp(first[axis], last[axis], fraction);
            result += offset * offset;
        }
        return result;
    }
};
} // namespace rgn::coordination_detail
