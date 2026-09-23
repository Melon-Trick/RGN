#include <beyond_the_stars/motion/trajectory/smoothing_algorithms.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

#include "beyond_the_stars/navigation/foundation/navigation_types.h"
namespace beyond_the_stars::trajectory_detail {
void coordinateSearch(KnotStep& c) {
    const auto current = c.current;
    const float step = c.step;
    const auto previous = (c.points[c.index - 1] - current).normalized();
    const auto next = (c.points[c.index + 1] - current).normalized();
    const auto bisector = (previous + next).normalized();
    const auto tangent = (next - previous).normalized();
    const Vec3 axis = std::abs(tangent.z) < .9F ? Vec3{0, 0, 1} : Vec3{1, 0, 0};
    const auto planeNormal = cross(previous, next).normalized();
    const auto lateral =
        cross(tangent, planeNormal.lengthSquared() > .5F ? planeNormal : axis).normalized();
    const auto normal = cross(tangent, lateral).normalized();
    const std::array directions{
        bisector, -bisector, tangent, -tangent, lateral, -lateral, normal, -normal};
    for (const auto direction : directions)
        if (direction.lengthSquared() >= .5F)
            c.consider(current + direction * step);
    // The exact local chord projection is not tied to the stencil's step grid.
    // Bound its displacement by this pass's step and the original knot envelope.
    const auto chord = c.points[c.index + 1] - c.points[c.index - 1];
    if (chord.lengthSquared() > 0) {
        const float fraction = std::clamp(
            dot(current - c.points[c.index - 1], chord) / chord.lengthSquared(), 0.F, 1.F);
        auto offset = c.points[c.index - 1] + chord * fraction - current;
        if (offset.length() > step)
            offset = offset.normalized(0) * step;
        c.consider(current + offset);
    }
}
} // namespace beyond_the_stars::trajectory_detail
