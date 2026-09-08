#pragma once

#include <beyond_the_stars/planning/core/navigation_corridor.h>

#include <memory>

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
};

} // namespace ground::portal_detail
} // namespace beyond_the_stars
