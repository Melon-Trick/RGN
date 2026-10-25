#pragma once

#include <rgn/navigation/foundation/navigation_types.h>

#include <array>

namespace rgn {

/// Continuous, agent-eroded aperture between two ground surfaces.
/// Endpoints are left/right in the forward traversal direction. Equal parameters on entry and
/// exit describe the same crossing; paired XY coordinates must coincide. Heights may differ.
/// The producer guarantees the entire aperture is traversable, not just its midpoint. Consumers
/// must still validate their provider-local paths to the selected crossing. This is not a jump,
/// animation link or a collision-free corridor through either provider.
/// Composition retains provider-resolved endpoints, including their metadata, rather than
/// reinserting a search representative after projection. A differing endpoint pair still needs
/// a motion certificate; the aperture alone does not certify its connecting chord.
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

} // namespace rgn
