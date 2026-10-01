#pragma once
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <span>

namespace motion_test {
/// Independent relative-segment oracle for the piecewise linear sphere traces.
inline bool separatedSweeps(std::span<const beyond_the_stars::Vec3> before,
                            std::span<const beyond_the_stars::Vec3> after,
                            double diameter) {
    if (before.size() != after.size() || !std::isfinite(diameter) || diameter < 0)
        return false;
    for (std::size_t i = 0; i < before.size(); ++i) {
        if (!before[i].finite() || !after[i].finite())
            return false;
        for (std::size_t j = 0; j < i; ++j) {
            const double x = double(before[i].x) - double(before[j].x);
            const double y = double(before[i].y) - double(before[j].y);
            const double z = double(before[i].z) - double(before[j].z);
            const double dx = double(after[i].x) - double(after[j].x) - x;
            const double dy = double(after[i].y) - double(after[j].y) - y;
            const double dz = double(after[i].z) - double(after[j].z) - z;
            const double square = dx * dx + dy * dy + dz * dz;
            const double phase =
                square > 0 ? std::clamp(-(x * dx + y * dy + z * dz) / square, 0., 1.) : 0.;
            if (std::hypot(x + phase * dx, y + phase * dy, z + phase * dz) < diameter)
                return false;
        }
    }
    return true;
}
} // namespace motion_test
