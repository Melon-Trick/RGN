#pragma once

#include <beyond_the_stars/navigation/pathfinding/core/navigation_corridor.h>
#include <beyond_the_stars/navigation/trajectory/trajectory_constraint.h>

#include <cstddef>
#include <memory>

namespace beyond_the_stars {

/// Swept-chord certificate against a query-owned Ground surface, not a physics simulator.
/// XY clearance is measured against the boundary of the triangle UNION: tessellation edges are
/// not walls. Z must remain within maximumSurfaceDeviation plus the captured vertical raster
/// resolution of the detailed surface (zero raster band for exact/synthetic surfaces). The radius
/// includes the fitter's curve error; the surface slope converts that error to a height bound.
/// This certifies a surface envelope, not exact surface projection or headroom outside baked data.
/// Supply additional clearance only when the agent's dimensions are already baked into the mesh.
///
/// Off-mesh transitions, vertical/degenerate faces and non-manifold edges are rejected. Unmatched
/// T-junctions are conservatively treated as walls; this can reject a safe curve, never bridge a
/// missing connection. A caller must keep actions separate and retain the original route on
/// failure. Construction is O(T log T), storage O(T), each chord O(T), capped by
/// maximumTriangles. The immutable snapshot is retained; rebuilding/destroying the provider cannot
/// change a certificate.
class GroundTrajectoryConstraint final : public TrajectoryConstraint {
public:
    /// Fits only the selected cells while retaining shared storage for the complete snapshot.
    GroundTrajectoryConstraint(const NavigationCorridorView& view,
                               float maximumSurfaceDeviation,
                               std::size_t maximumTriangles);
    GroundTrajectoryConstraint(std::shared_ptr<const NavigationCorridorSnapshot> snapshot,
                               float maximumSurfaceDeviation,
                               std::size_t maximumTriangles);
    ~GroundTrajectoryConstraint() override;
    GroundTrajectoryConstraint(GroundTrajectoryConstraint&&) noexcept;
    GroundTrajectoryConstraint& operator=(GroundTrajectoryConstraint&&) noexcept;
    GroundTrajectoryConstraint(const GroundTrajectoryConstraint&) = delete;
    GroundTrajectoryConstraint& operator=(const GroundTrajectoryConstraint&) = delete;

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] TrajectoryConstraintStamp stamp() const override;
    [[nodiscard]] bool contains(Vec3 point) const override;
    [[nodiscard]] bool permitsSegment(Vec3 start, Vec3 end, float radius) const override;

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};

} // namespace beyond_the_stars
