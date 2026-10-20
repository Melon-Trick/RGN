#include "guidance_support.h"

#include <rgn/framework/hashing/hash_mix.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/constraints/stationary_sphere_chord.h>
#include <rgn/motion/control/navigation_stationary_ground.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_interruption.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/world/geometry/trajectory_constraint.h>
#include <rgn/world/geometry/trajectory_constraint_execution.h>
#include <rgn/world/geometry/trajectory_segment_query.h>

#include <algorithm>
#include <atomic>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <stdexcept>
#include <utility>

namespace rgn_editor::arrival_detail {
using namespace rgn;
StationaryGuidanceSupport::StationaryGuidanceSupport(
    std::shared_ptr<const TrajectoryConstraint> terrain,
    std::shared_ptr<const StationaryBodies> bodies,
    NavigationStationaryGroundBody mover,
    float clearance,
    std::size_t maximumChecks)
    : terrain_(std::move(terrain)), bodies_(std::move(bodies)), mover_(mover),
      clearance_(clearance), maximumChecks_(maximumChecks) {
    const auto scalar = [&](float value) {
        geometryFingerprint_ = foundation_detail::combineHash(geometryFingerprint_,
                                                              std::bit_cast<std::uint32_t>(value));
    };
    const auto vector = [&](Vec3 value) {
        scalar(value.x);
        scalar(value.y);
        scalar(value.z);
    };
    vector(mover_.centerOffset);
    scalar(mover_.radius);
    scalar(clearance_);
    for (const auto& body : *bodies_) {
        vector(body.position);
        vector(body.centerOffset);
        scalar(body.radius);
    }
    // O(B) construction and O(1) retained fingerprint. Each later stamp is O(1)
    // local work plus the terrain's own stamp, instead of rehashing B observations.
    // Like the existing body-support stamp this is a change token, not a collision
    // certificate or globally unique identifier. The geometry itself remains owned.
}

PathStatus
StationaryGuidanceSupport::configure(const QueryControl& actor,
                                     const QueryControl& global,
                                     const std::shared_ptr<RetainedMemoryBudget>& budget) {
    if (actor.observer || global.observer || (actor.memoryBudget && actor.memoryBudget != budget)
        || (global.memoryBudget && global.memoryBudget != budget))
        return PathStatus::invalidRequest;
    using Signal = decltype(actor.cancellationFlag);
    const auto maximum = std::numeric_limits<std::size_t>::max() / sizeof(Signal);
    // One additional slot is the global primary signal; the actor primary keeps its
    // dedicated field. Preserve all nested runtime flags and the earliest deadline.
    if (global.runtimeCancellationFlags.size() >= maximum
        || actor.runtimeCancellationFlags.size()
               > maximum - global.runtimeCancellationFlags.size() - 1)
        return PathStatus::budgetExceeded;
    const auto count =
        actor.runtimeCancellationFlags.size() + global.runtimeCancellationFlags.size() + 1;
    signals_ = budget->tryReserve(count * sizeof(Signal));
    if (!signals_)
        return PathStatus::budgetExceeded;
    execution_.runtimeCancellationFlags.reserve(count);
    execution_.cancellationFlag = actor.cancellationFlag;
    execution_.deadline = std::min(actor.deadline, global.deadline);
    execution_.memoryBudget = budget;
    // O(F) time and admitted O(F) retained storage for F input signals. Direct append
    // preserves semantics even for duplicates, avoiding quadratic deduplication.
    // Polling still costs O(F) per cooperative check; no constant-time claim is made.
    for (const auto& flag : actor.runtimeCancellationFlags)
        execution_.runtimeCancellationFlags.push_back(flag);
    execution_.runtimeCancellationFlags.push_back(global.cancellationFlag);
    for (const auto& flag : global.runtimeCancellationFlags)
        execution_.runtimeCancellationFlags.push_back(flag);
    return query_detail::interruptionStatus(execution_);
}
TrajectoryConstraintStamp StationaryGuidanceSupport::stamp() const {
    auto value = terrain_->stamp();
    value.revision ^= geometryFingerprint_;
    return value;
}
NavigationStationaryGroundWork& StationaryGuidanceSupport::proposalWork() {
    if (sealed_.load())
        throw std::logic_error("guidance proposal already sealed");
    return work_;
}
void StationaryGuidanceSupport::finishProposal() {
    // This transition occurs once on the construction thread, before publication or
    // fitting. No method can reopen/reset the serial proposal's spent credits.
    if (sealed_.load())
        throw std::logic_error("guidance proposal already sealed");
    broad_.store(work_.broadVisits);
    pairs_.store(work_.pairChecks);
    terrainQueries_.store(work_.terrainChecks);
    sealed_.store(true);
}
bool StationaryGuidanceSupport::concurrentTrajectoryQueries() const noexcept {
    const auto* capability = dynamic_cast<const ConcurrentTrajectoryQueries*>(terrain_.get());
    return sealed_.load() && capability && capability->concurrentTrajectoryQueries();
}
void StationaryGuidanceSupport::beginExecution() {
    if (!sealed_.load() || executing_.load() || status() != PathStatus::success)
        throw std::logic_error("guidance preparation is not publishable");
    preparationPairs_ = pairs_.load();
    executing_.store(true);
}
void StationaryGuidanceSupport::refuse(PathStatus status) const {
    auto expected = PathStatus::success;
    static_cast<void>(status_.compare_exchange_strong(expected, status));
}
bool StationaryGuidanceSupport::check() const {
    if (!sealed_.load() || status() != PathStatus::success)
        return false;
    const auto interruption = query_detail::interruptionStatus(execution_);
    if (interruption != PathStatus::success)
        refuse(interruption);
    return status() == PathStatus::success;
}
bool StationaryGuidanceSupport::increment(std::atomic_size_t& value, std::size_t maximum) const {
    auto observed = value.load();
    // O(1) uncontended, O(1+R) for R failed CAS attempts under contention; O(1)
    // storage. There is no worst-case lock-free latency promise. Successful claims
    // are globally bounded by maximum, never refunded or wrapped. No lock is held
    // across cancellation/terrain callbacks and no duplicated per-worker quota exists.
    for (;;) {
        if (observed >= maximum) {
            refuse(PathStatus::budgetExceeded);
            return false;
        }
        if (value.compare_exchange_weak(observed, observed + 1))
            return true;
    }
}
bool StationaryGuidanceSupport::contains(Vec3 point) const {
    return permitsSegment(point, point, clearance_);
}
namespace {
TrajectorySegmentStatus segmentFailure(PathStatus status) noexcept {
    switch (status) {
        case PathStatus::invalidRequest:
            return TrajectorySegmentStatus::invalidRequest;
        case PathStatus::budgetExceeded:
            return TrajectorySegmentStatus::budgetExceeded;
        case PathStatus::staleVolume:
            return TrajectorySegmentStatus::staleSource;
        case PathStatus::cancelled:
            return TrajectorySegmentStatus::cancelled;
        case PathStatus::timedOut:
            return TrajectorySegmentStatus::timedOut;
        case PathStatus::noPath:
            return TrajectorySegmentStatus::rejected;
        case PathStatus::success:
        case PathStatus::partial:
            return TrajectorySegmentStatus::unclassifiedRefusal;
    }
    return TrajectorySegmentStatus::unclassifiedRefusal;
}
} // namespace
bool StationaryGuidanceSupport::permitsSegment(Vec3 from, Vec3 to, float radius) const {
    return evaluateSegment(
               from,
               to,
               radius,
               [](const TrajectoryConstraint& terrain, Vec3 first, Vec3 last, float clearance) {
                   return terrain.permitsSegment(first, last, clearance)
                              ? TrajectorySegmentStatus::permitted
                              : TrajectorySegmentStatus::rejected;
               })
           == TrajectorySegmentStatus::permitted;
}
TrajectorySegmentStatus
StationaryGuidanceSupport::classifySegment(Vec3 from, Vec3 to, float radius) const {
    return evaluateSegment(
        from,
        to,
        radius,
        [](const TrajectoryConstraint& terrain, Vec3 first, Vec3 last, float clearance) {
            return classifyTrajectorySegment(terrain, first, last, clearance);
        });
}
template <class TerrainQuery>
TrajectorySegmentStatus StationaryGuidanceSupport::evaluateSegment(
    Vec3 from, Vec3 to, float radius, const TerrainQuery& query) const {
    if (!check())
        return segmentFailure(status());
    if (!validTrajectorySegmentInput(from, to, radius))
        return TrajectorySegmentStatus::invalidRequest;
    const auto before = terrain_->stamp();
    const motion_detail::StationarySphereChord chord(
        from,
        to,
        mover_.centerOffset,
        mover_.radius,
        std::max(0., static_cast<double>(radius) - static_cast<double>(clearance_)));
    if (!chord.finite())
        return TrajectorySegmentStatus::unclassifiedRefusal;
    // O(B*(1+F)+R) local work for B bodies, F control signals and R CAS retries;
    // O(1) scratch. In serialized execution R is absent apart from spurious failures.
    // The shared broad certificate can skip narrow checks but never visits, quotas,
    // float integration reserves or terrain. Curves add their certified chord error.
    // Terrain callbacks, fitting, routing and destruction retain their own costs.
    for (const auto& body : *bodies_) {
        if (!check() || !increment(broad_, std::numeric_limits<std::size_t>::max()))
            return segmentFailure(status());
        const auto pair = chord.pair(body.position, body.centerOffset, body.radius);
        if (pair.broadSeparated())
            continue;
        // The proposal/fitter share preparation credits. Published execution has no
        // search: each call performs <= B narrow tests, B bounded by maximumAgents.
        // Lifetime telemetry is not an expiry timer. Native step/forecast quotas stay
        // active independently; even telemetry refuses arithmetic overflow.
        const auto limit =
            executing_.load() ? std::numeric_limits<std::size_t>::max() : maximumChecks_;
        if (!increment(pairs_, limit))
            return segmentFailure(status());
        if (!pair.narrowSeparated())
            return TrajectorySegmentStatus::rejected;
    }
    if (!check() || !increment(terrainQueries_, std::numeric_limits<std::size_t>::max()))
        return segmentFailure(status());
    const auto permitted = query(*terrain_, from, to, radius);
    if (terrain_->stamp() != before) {
        refuse(PathStatus::staleVolume);
        return segmentFailure(status());
    }
    return check() ? permitted : segmentFailure(status());
}
} // namespace rgn_editor::arrival_detail
