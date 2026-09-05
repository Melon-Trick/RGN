#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <cstdint>

namespace beyond_the_stars {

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
};

/// Borrowed Volume adapter; use an immutableSnapshot for concurrent world mutation.
class VolumeTrajectoryConstraint final : public TrajectoryConstraint {
public:
    explicit VolumeTrajectoryConstraint(const Volume& volume) noexcept : volume_(&volume) {}
    [[nodiscard]] TrajectoryConstraintStamp stamp() const override;
    [[nodiscard]] bool contains(Vec3 point) const override;
    [[nodiscard]] bool permitsSegment(Vec3 start, Vec3 end, float radius) const override;

private:
    const Volume* volume_;
};

} // namespace beyond_the_stars
