#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <array>

namespace beyond_the_stars {

/// Continuous, agent-eroded aperture between two ground surfaces.
/// Endpoints are left/right in the forward traversal direction. Equal parameters on entry and
/// exit describe the same crossing; paired XY coordinates must coincide. Heights may differ.
/// The producer guarantees the entire aperture is traversable, not just its midpoint. Consumers
/// must still validate their provider-local paths to the selected crossing. This is not a jump,
/// animation link or a collision-free corridor through either provider.
struct NavigationTransitionPortal {
    std::array<Vec3, 2> entry{};
    std::array<Vec3, 2> exit{};

    bool operator==(const NavigationTransitionPortal&) const noexcept = default;

    [[nodiscard]] bool valid() const noexcept {
        return entry[0].finite() && entry[1].finite() && exit[0].finite() && exit[1].finite()
               && entry[0].x == exit[0].x && entry[0].y == exit[0].y && entry[1].x == exit[1].x
               && entry[1].y == exit[1].y && (entry[0].x != entry[1].x || entry[0].y != entry[1].y);
    }

    [[nodiscard]] NavigationTransitionPortal reversed() const noexcept {
        return {{exit[1], exit[0]}, {entry[1], entry[0]}};
    }
};

} // namespace beyond_the_stars
