#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_inspection.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_capabilities.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <cstdint>
#include <memory>
#include <optional>

namespace beyond_the_stars {
struct NavigationIncrementalSettings;
struct NavigationProviderGraphCapture;

/// Uniform path-query interface implemented by every navigation domain.
///
/// Implementations are expected to be safe for concurrent const queries. Registry clients retain
/// providers through shared ownership, so their snapshots may outlive the originating world state.
/// This is a Planning input contract, not a registry or a backend factory. Concrete Ground,
/// Surface and SVO adapters own their navigation data outside this package. New backends implement
/// this contract without adding a dependency from the multi-domain search to their implementation.
class INavigationProvider {
public:
    INavigationProvider() = default;
    INavigationProvider(const INavigationProvider&) = default;
    INavigationProvider& operator=(const INavigationProvider&) = default;
    INavigationProvider(INavigationProvider&&) = default;
    INavigationProvider& operator=(INavigationProvider&&) = default;
    virtual ~INavigationProvider() = default;
    /// Returns the movement/navigation domain served by this provider.
    [[nodiscard]] virtual NavDomain domain() const noexcept = 0;
    [[nodiscard]] virtual bool valid() const noexcept = 0;
    [[nodiscard]] virtual Aabb bounds() const noexcept = 0;
    /// Declares effective query features. Custom providers default to unknown, never inferred
    /// from their domain tag. The descriptor does not validate an individual body or request.
    [[nodiscard]] virtual QueryCapabilities queryCapabilities() const noexcept {
        return {};
    }
    /// Optional domain-neutral inspection. Availability must not be inferred from empty buffers.
    [[nodiscard]] virtual NavigationInspection
    inspect(const InspectionSettings& settings = {}) const;
    /// Identity of the currently published query data, monotonically increasing without reuse.
    /// Mutable providers advance it on every successful publication, including refinement, but
    /// not failed/unchanged updates. Zero is the default for immutable providers or integrations
    /// using explicit Engine invalidation. This is a cache-coherence token, not a path-validity
    /// certificate: in-flight queries may retain an older coherent snapshot. Call outside cache
    /// locks because implementations may synchronize publication internally.
    [[nodiscard]] virtual std::uint64_t revision() const noexcept {
        return 0;
    }
    /// Checked publication identity. An unavailable revision must never become a cache hit or
    /// a valid retained-route stamp. Legacy providers inherit their ordinary revision value.
    [[nodiscard]] virtual std::optional<std::uint64_t> queryRevision() const noexcept {
        return revision();
    }
    [[nodiscard]] virtual PathResult
    findPath(Vec3 start, Vec3 goal, const QueryOptions& options = {}) const = 0;
    /// Optional fine graph. Unsupported bodies, policies and budgets are refused explicitly.
    /// Stable node IDs retain their meaning across revisions of this provider.
    [[nodiscard]] virtual NavigationProviderGraphCapture
    captureRoutingGraph(const QueryOptions& options,
                        const NavigationIncrementalSettings& limits) const;
    /// Evaluates one graph-search candidate. The default keeps the complete path so providers
    /// without a specialized estimator are never queried twice.
    [[nodiscard]] virtual PathEstimate
    estimatePath(Vec3 start, Vec3 goal, const QueryOptions& options = {}) const;
    /// Optional retained swept-segment oracle matching this path's source identity and revisions.
    /// Null explicitly keeps discrete following. Never return live mutable geometry or certify
    /// a stale path using a newer snapshot. Ownership belongs to the resulting execution plan.
    [[nodiscard]] virtual std::shared_ptr<const TrajectoryConstraint>
    captureMotionConstraint(const Path& path) const;
};

} // namespace beyond_the_stars
