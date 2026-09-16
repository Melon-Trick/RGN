#pragma once
#include <beyond_the_stars/navigation/foundation/navigation_topology.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_setup.h>

#include <functional>
#include <memory>
#include <span>
#include <utility>

namespace beyond_the_stars {

class Volume;

/// Stateless direct-query facade over one or more immutable/mutable volumes.
///
/// Algorithm selection belongs to QueryOptions; reusable application policies are compiled through
/// registries and supplied through QueryOptions::policies. Calls are synchronous and do not retain
/// spans, volumes, routes or options after returning. Use NavigationQueryScheduler for bounded
/// background execution against immutable snapshots.
class NavigationPlanner final {
public:
    /// Finds a path entirely inside @p volume.
    /// @param volume Navigation volume queried synchronously.
    /// @param start World-space starting point, projected/validated by the selected query pipeline.
    /// @param goal World-space requested destination.
    /// @param options Per-query filters, costs, limits and compiled policies.
    [[nodiscard]] static PathResult
    findPath(const Volume& volume, Vec3 start, Vec3 goal, const QueryOptions& options = {});
    /// Configures one query and executes it through the same validation/search pipeline.
    template <class Configure>
        requires std::invocable<Configure, QuerySetup&>
    [[nodiscard]] static PathResult
    findPath(const Volume& volume, Vec3 start, Vec3 goal, Configure&& configure) {
        QuerySetup setup;
        std::invoke(std::forward<Configure>(configure), setup);
        return findPath(volume, start, goal, setup.value_);
    }
    /// Finds a cross-volume path using mutable shared volume handles.
    /// @param volumes Candidate navigation volumes; handles are not retained after the call.
    /// @param start World-space starting point.
    /// @param goal World-space requested destination.
    /// @param options Per-query filters, costs, limits and compiled policies.
    /// @param maximumInterVolumeGap Maximum endpoint separation bridged between volumes.
    [[nodiscard]] static PathResult findPath(std::span<const std::shared_ptr<Volume>> volumes,
                                             Vec3 start,
                                             Vec3 goal,
                                             const QueryOptions& options = {},
                                             float maximumInterVolumeGap = 0.0F);
    /// Finds a cross-volume path using immutable volume snapshots.
    [[nodiscard]] static PathResult findPath(std::span<const std::shared_ptr<const Volume>> volumes,
                                             Vec3 start,
                                             Vec3 goal,
                                             const QueryOptions& options = {},
                                             float maximumInterVolumeGap = 0.0F);
    /// Solves fine path segments constrained to a precomputed topology @p route.
    [[nodiscard]] static PathResult
    findPathAlongRoute(std::span<const std::shared_ptr<Volume>> volumes,
                       Vec3 start,
                       Vec3 goal,
                       const NavigationRoute& route,
                       const QueryOptions& options = {});
    /// Immutable-volume overload of findPathAlongRoute().
    [[nodiscard]] static PathResult
    findPathAlongRoute(std::span<const std::shared_ptr<const Volume>> volumes,
                       Vec3 start,
                       Vec3 goal,
                       const NavigationRoute& route,
                       const QueryOptions& options = {});
};

} // namespace beyond_the_stars
