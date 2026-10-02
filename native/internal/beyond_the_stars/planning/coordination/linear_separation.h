#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace beyond_the_stars::coordination_detail {
// Double-precision relative displacement shared by the exact contact solver and
// candidate-time probes. A probe is never a replacement for a real segment test.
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
} // namespace beyond_the_stars::coordination_detail
