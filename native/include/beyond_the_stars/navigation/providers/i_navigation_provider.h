#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <memory>

namespace beyond_the_stars {

class Volume;

/// Uniform path-query interface implemented by every navigation domain.
///
/// Implementations are expected to be safe for concurrent const queries. Registry clients retain
/// providers through shared ownership, so their snapshots may outlive the originating world state.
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
    [[nodiscard]] virtual PathResult
    findPath(Vec3 start, Vec3 goal, const QueryOptions& options = {}) const = 0;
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

/// Adapts an immutable volumetric navigation snapshot to INavigationProvider.
class VolumeNavigationProvider final : public INavigationProvider {
public:
    /// Retains @p volume. A null volume creates an invalid provider.
    explicit VolumeNavigationProvider(std::shared_ptr<const Volume> volume);

    [[nodiscard]] NavDomain domain() const noexcept override;
    [[nodiscard]] bool valid() const noexcept override;
    [[nodiscard]] Aabb bounds() const noexcept override;
    [[nodiscard]] PathResult
    findPath(Vec3 start, Vec3 goal, const QueryOptions& options = {}) const override;
    [[nodiscard]] std::shared_ptr<const TrajectoryConstraint>
    captureMotionConstraint(const Path& path) const override;
    [[nodiscard]] const std::shared_ptr<const Volume>& volume() const noexcept {
        return volume_;
    }

private:
    std::shared_ptr<const Volume> volume_;
};

} // namespace beyond_the_stars
