#pragma once
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/world/geometry/trajectory_constraint_execution.h>
#include <rgn/world/geometry/trajectory_segment_query.h>

#include <cstdint>
#include <memory>
#include <utility>

namespace rgn {

class Volume;

/// Identity of the immutable navigation data against which a curve was validated.
struct TrajectoryConstraintStamp {
    NavDomain domain;
    std::uint64_t source{};
    std::uint64_t revision{};
    bool operator==(const TrajectoryConstraintStamp&) const noexcept = default;
};

/// Domain-independent swept-chord oracle used by the single Hermite fitter.
/// The caller owns the constraint throughout build/retarget. Implementations must use a stable
/// snapshot, accept finite points only and certify the ENTIRE swept segment, not sampled endpoints.
/// radius includes agent clearance plus the certified curve-to-chord error. No provider query,
/// storage layout or host-specific physics is implied by this contract. The fitter does not retain
/// this object; its stamp is retained for staleness checks. A false result rejects a candidate.
class TrajectoryConstraint {
public:
    TrajectoryConstraint() = default;
    virtual ~TrajectoryConstraint() = default;
    TrajectoryConstraint(const TrajectoryConstraint&) = default;
    TrajectoryConstraint& operator=(const TrajectoryConstraint&) = default;
    TrajectoryConstraint(TrajectoryConstraint&&) = default;
    TrajectoryConstraint& operator=(TrajectoryConstraint&&) = default;
    [[nodiscard]] virtual TrajectoryConstraintStamp stamp() const = 0;
    [[nodiscard]] virtual bool contains(Vec3 point) const = 0;
    [[nodiscard]] virtual bool permitsSegment(Vec3 start, Vec3 end, float radius) const = 0;
    /// Soft clearance score only, never a collision certificate. Default probes extra spherical
    /// room in five bounded steps. A surface/host may score lateral room independently of support.
    [[nodiscard]] virtual float preferredRoom(Vec3 point, float radius, float horizon) const;
};

/// Volume oracle with optional snapshot ownership. The borrowed overload is for synchronous use;
/// retained plans use the owning overload with Volume::immutableSnapshot().
/// Conservative sphere advancement uses exact point-to-occupied-voxel clearance and the volume
/// boundary. The 1-Lipschitz distance bound certifies entire segments, including off-center bodies.
/// Each segment is bounded by the volume spatial-query check budget; exhaustion returns false.
/// Memory is O(1) per segment plus the retained COW snapshot/clearance cache. This certifies the
/// voxel model, not unvoxelized host geometry, and does not certify acceleration/action execution.
/// Regression: volume-motion; end-to-end measurement: navigation-engine benchmark.
class VolumeTrajectoryConstraint final : public TrajectoryConstraint,
                                         public ClassifiedTrajectoryQueries {
public:
    [[nodiscard]] bool concurrentTrajectoryQueries() const noexcept override {
        return static_cast<bool>(snapshot_);
    }
    explicit VolumeTrajectoryConstraint(const Volume& volume) noexcept : borrowed_(&volume) {}
    explicit VolumeTrajectoryConstraint(std::shared_ptr<const Volume> snapshot) noexcept
        : snapshot_(std::move(snapshot)) {}
    [[nodiscard]] TrajectoryConstraintStamp stamp() const override;
    [[nodiscard]] bool contains(Vec3 point) const override;
    [[nodiscard]] bool permitsSegment(Vec3 start, Vec3 end, float radius) const override;
    /// Same physical kernel, with per-query refusal provenance and no last-error state.
    [[nodiscard]] TrajectorySegmentStatus
    classifySegment(Vec3 start, Vec3 end, float radius) const override;
    [[nodiscard]] float preferredRoom(Vec3 point, float radius, float horizon) const override;

private:
    std::shared_ptr<const Volume> snapshot_;
    const Volume* borrowed_{};
    [[nodiscard]] const Volume* volume() const noexcept {
        return snapshot_ ? snapshot_.get() : borrowed_;
    }
};

} // namespace rgn
