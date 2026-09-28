#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/incremental/navigation_incremental_routes.h>

#include <array>
#include <cmath>
#include <optional>

namespace bts_editor {
/// Three line segments, independent of the graphics backend and valid for vertical flight.
inline std::optional<std::array<beyond_the_stars::Vec3, 6>>
flowArrow(const beyond_the_stars::NavigationFlowEntry& entry, float length) {
    using namespace beyond_the_stars;
    if (!entry.reachable || !entry.position.finite() || !entry.direction.finite()
        || !std::isfinite(entry.cost) || !std::isfinite(length) || length <= 0
        || entry.direction.lengthSquared() < .5F)
        return {};
    const auto direction = entry.direction.normalized();
    const auto side =
        cross(direction, std::abs(direction.z) < .9F ? Vec3{0, 0, 1} : Vec3{0, 1, 0}).normalized();
    const auto tip = entry.position + direction * length;
    const auto back = tip - direction * (length * .3F);
    return std::array<Vec3, 6>{entry.position,
                               tip,
                               tip,
                               back + side * (length * .15F),
                               tip,
                               back - side * (length * .15F)};
}
} // namespace bts_editor
