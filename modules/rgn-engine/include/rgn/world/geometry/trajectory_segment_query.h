#pragma once

#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/world/geometry/trajectory_constraint_execution.h>

#include <cmath>
#include <cstdint>

namespace rgn {
class TrajectoryConstraint;

/// Stable result identities. Only rejected classifies a completed geometric refusal.
/// Unknown legacy refusals, invalid inputs and execution/resource failures never
/// authorize another policy. Exceptions propagate; no callback debit is refunded.
enum class TrajectorySegmentStatus : std::int32_t {
    permitted,
    rejected,
    invalidRequest,
    budgetExceeded,
    staleSource,
    cancelled,
    timedOut,
    unclassifiedRefusal
};

/// Finite segment endpoints and a nonnegative finite swept-sphere radius.
[[nodiscard]] inline bool validTrajectorySegmentInput(Vec3 start, Vec3 end, float radius) noexcept {
    return start.finite() && end.finite() && std::isfinite(radius) && radius >= 0;
}
/// Reject unknown wire identities without guessing a reason for refusal.
[[nodiscard]] inline bool validTrajectorySegmentStatus(TrajectorySegmentStatus status) noexcept {
    return status >= TrajectorySegmentStatus::permitted
           && status <= TrajectorySegmentStatus::unclassifiedRefusal;
}

/// Optional detailed read port. Reuses the existing concurrent-read capability:
/// implementations may report false for owner-only queries. The immutable oracle
/// and all dependencies remain alive throughout the synchronous call. A result
/// describes THIS query, never a mutable last-error shared between unrelated jobs.
/// Permission must agree with permitsSegment for the same snapshot and inputs.
/// No output/state is published and exceptions retain their original propagation.
class ClassifiedTrajectoryQueries : public ConcurrentTrajectoryQueries {
public:
    [[nodiscard]] virtual TrajectorySegmentStatus
    classifySegment(Vec3 start, Vec3 end, float radius) const = 0;
};

/// Query an optional detailed port, or preserve an older oracle's permission.
/// A legacy false is unclassifiedRefusal, never inferred to mean collision.
/// Invalid inputs invoke no oracle. O(1) adapter storage and one oracle call;
/// RTTI traversal, the oracle's work/allocation/reclamation and exceptions are separate.
[[nodiscard]] TrajectorySegmentStatus
classifyTrajectorySegment(const TrajectoryConstraint&, Vec3 start, Vec3 end, float radius);
} // namespace rgn
