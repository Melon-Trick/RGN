#pragma once

#include <beyond_the_stars/planning/core/navigation_corridor.h>

#include <array>
#include <memory>
#include <vector>

namespace beyond_the_stars {
class GroundNavigationProvider;

namespace ground::portal_detail {

/// Internal access to the immutable detailed walkable surface used for portal publication.
/// Reuses corridor extraction, excludes link cells and never reads mutable renderer traces.
/// O(V+T+P) copy/scratch, bounded by the baked mesh; allocation failure aborts publication.
/// Providers must stay immutable during capture, as in the stream's candidate tile table.
struct SurfaceAccess {
    [[nodiscard]] static std::shared_ptr<const NavigationCorridorSnapshot>
    capture(const GroundNavigationProvider& provider);
    /// Actual snapped endpoints of fully attached links; no rejected candidates or debug traces.
    /// Direction and action identity remain owned by the provider executing the link.
    [[nodiscard]] static std::vector<std::array<Vec3, 2>>
    traversals(const GroundNavigationProvider& provider);
};

} // namespace ground::portal_detail
} // namespace beyond_the_stars
