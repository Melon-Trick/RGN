#pragma once
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <cmath>
#include <limits>
namespace beyond_the_stars::moving_formation_detail {
struct Work;
// Conservative local AABB of generated slot centres, including the guide origin. Bodies
// remain part of the shared width/support contract. This bounds candidate endpoint layouts,
// not intermediate deformation excursions; final timed chords always retain their oracle.
class LayoutEnvelope {
    Vec3 low_{}, high_{};

public:
    void extend(Vec3 point) noexcept {
        low_ = {std::min(low_.x, point.x), std::min(low_.y, point.y), std::min(low_.z, point.z)};
        high_ = {
            std::max(high_.x, point.x), std::max(high_.y, point.y), std::max(high_.z, point.z)};
    }
    [[nodiscard]] double extent(const NavigationTransform& frame, Vec3 travel) const noexcept {
        if (!travel.finite())
            return std::numeric_limits<double>::infinity();
        const double length = std::hypot(double(travel.x), double(travel.y), double(travel.z));
        if (length == 0)
            return 0;
        const auto projection = [&](Vec3 axis) {
            return (double(axis.x) * double(travel.x) + double(axis.y) * double(travel.y)
                    + double(axis.z) * double(travel.z))
                   / length;
        };
        const double x = projection(frame.forward.normalized()), y = projection(frame.right()),
                     z = projection(frame.up.normalized());
        return x * double(x < 0 ? low_.x : high_.x) + y * double(y < 0 ? low_.y : high_.y)
               + z * double(z < 0 ? low_.z : high_.z);
    }
};
// Adaptive width is the minimum of a subset of measured widths and the requested width.
// Generating every such endpoint mode closes the set in one pass; no epsilon or iterative
// width/layout feedback is required. All generation and scratch use the same Work budget.
[[nodiscard]] LayoutEnvelope layoutEnvelope(Work&, float maximumRadius);
} // namespace beyond_the_stars::moving_formation_detail
