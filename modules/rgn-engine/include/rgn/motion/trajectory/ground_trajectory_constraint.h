#pragma once
#include <rgn/planning/core/navigation_corridor.h>
#include <rgn/world/geometry/trajectory_constraint.h>
#include <rgn/world/geometry/trajectory_segment_query.h>

#include <cstddef>
#include <memory>
#include <span>

namespace rgn {

/// Swept-chord certificate against a query-owned Ground surface, not a physics simulator.
/// XY clearance is measured against the boundary of the triangle UNION: tessellation edges are
/// not walls. Z must remain within maximumSurfaceDeviation plus the captured vertical raster
/// resolution of the detailed surface (zero raster band for exact/synthetic surfaces). The radius
/// includes the fitter's curve error; the surface slope converts that error to a height bound.
/// This certifies a surface envelope, not exact surface projection or headroom outside baked data.
/// Supply additional clearance only when the agent's dimensions are already baked into the mesh.
/// With zero extra radius, the closed baked boundary is supported, including action endpoints;
/// continuous triangle connectivity is still required. Positive tubes must clear that boundary.
///
/// Off-mesh transitions, vertical/degenerate faces and non-manifold selected input views are
/// rejected. Unmatched T-junctions within one source are conservatively treated as walls; this can
/// reject a safe curve, never bridge a missing connection. A caller must keep actions separate and
/// retain the original route on failure. Construction is O(T log T), storage O(T), each chord O(T),
/// capped by maximumTriangles. The immutable snapshot is retained; rebuilding/destroying the
/// provider cannot change a certificate.
class GroundTrajectoryConstraint final : public TrajectoryConstraint,
                                         public ClassifiedTrajectoryQueries {
public:
    /// Fits only the selected cells while retaining shared storage for the complete snapshot.
    GroundTrajectoryConstraint(const NavigationCorridorView& view,
                               float maximumSurfaceDeviation,
                               std::size_t maximumTriangles);
    /// Certifies the union of explicitly selected views from a continuous route. Sources remain
    /// independently owned, including their edge incidence. Equal edge coordinates across views
    /// do not weld them into one input manifold. Connections require oppositely oriented exact
    /// shared 3-D edges or coplanar positive-area overlap (including positive-length shared
    /// T-edges), never a proximity epsilon. Internal edge portions are subtracted using
    /// double-precision intervals, rounded toward retaining wall. Identical triangles from
    /// different views are counted once in the union; duplicates within one view remain invalid.
    /// The input triangle sum (before deduplication) consumes the budget. Mixed raster resolutions
    /// use the smallest band, a conservative bound for every source. The triangle cap also bounds
    /// candidate pair checks to three per budgeted triangle. With T input triangles, C candidate
    /// checks and P accepted pairs, storage is O(T+P), construction O(T log T + C + P log P), and a
    /// chord O(T+P); exhaustion rejects this optional union, not the original route.
    GroundTrajectoryConstraint(std::span<const NavigationCorridorView> views,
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

    [[nodiscard]] bool concurrentTrajectoryQueries() const noexcept override {
        return true;
    }
    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] TrajectoryConstraintStamp stamp() const override;
    [[nodiscard]] bool contains(Vec3 point) const override;
    [[nodiscard]] bool permitsSegment(Vec3 start, Vec3 end, float radius) const override;
    /// Immutable chord query, using the existing O(T) coverage scratch for T triangles.
    /// Invalid sources/inputs are not geometric refusals.
    [[nodiscard]] TrajectorySegmentStatus
    classifySegment(Vec3 start, Vec3 end, float radius) const override;
    /// Soft XY room inside the selected surface union, independent of vertical support tolerance.
    /// The original radius must still be supported; this score does not certify an enlarged body.
    [[nodiscard]] float preferredRoom(Vec3 point, float radius, float horizon) const override;

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};

} // namespace rgn
