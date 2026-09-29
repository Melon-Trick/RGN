#include <beyond_the_stars/motion/control/formation_motion_validation.h>
#include <beyond_the_stars/motion/control/moving_formation_failure.h>
#include <beyond_the_stars/motion/control/navigation_moving_formation.h>
#include <beyond_the_stars/planning/core/query_failure.h>
#include <beyond_the_stars/planning/core/query_interruption.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>

#include "beyond_the_stars/motion/control/movement_controller.h"
#include "beyond_the_stars/navigation/foundation/memory/shared_budget_allocator.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/planning/coordination/navigation_reservations.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/planning/core/query_options.h"

namespace beyond_the_stars {
NavigationMovingFormationStep
stepMovingFormation(const NavigationMovingFormationResult& timeline,
                    std::span<const NavigationMovingFormationAgent> observations,
                    std::size_t point,
                    const NavigationReservations* reservations,
                    std::uint64_t revision,
                    const QueryControl& execution) {
    using Reason = NavigationMovingFormationFailure;
    NavigationMovingFormationStep result(execution.memoryBudget.get());
    const auto fail = [&](PathStatus status, Reason failure) {
        result.failure = failure;
        throw query_detail::QueryFailure{status};
    };
    if (timeline.status != PathStatus::success || observations.empty()
        || observations.size() != timeline.tracks.size() || !std::isfinite(timeline.timeStep)
        || timeline.timeStep <= 0)
        return result;
    const auto count = timeline.tracks.front().points.size();
    if (count < 2 || point >= count - 1)
        return result;
    const auto expectedVelocity = [&](const auto& track, std::size_t index) {
        return index ? (track.points[index].position - track.points[index - 1].position)
                           / timeline.timeStep
                     : Vec3{};
    };
    try {
        result.next.reserve(observations.size());
        result.commands.reserve(observations.size());
        for (std::size_t member = 0; member < observations.size(); ++member) {
            const auto interruption = query_detail::interruptionStatus(execution);
            if (interruption != PathStatus::success)
                fail(interruption, Reason::interrupted);
            const auto& observed = observations[member];
            const auto& state = observed.observed;
            const auto& track = timeline.tracks[member];
            if (observed.id != track.agent || track.points.size() != count || !state.valid()
                || !observed.profile.valid() || !observed.terrain
                || observed.profile.moveOnlyInFacingDirection
                || !std::isfinite(observed.clearanceRadius) || observed.clearanceRadius < 0
                || !std::isfinite(observed.reservationRadius)
                || observed.reservationRadius < observed.profile.radius
                || !observed.profile.supports(track.support.domain)
                || observed.reservationRadius != track.radius
                || !observed.reservationOffset.finite()
                || observed.reservationOffset != track.reservationOffset)
                fail(PathStatus::invalidRequest, Reason::unsupportedCapability);
            if (observed.terrain->stamp() != track.support)
                fail(PathStatus::staleVolume, Reason::terrain);
            const auto velocity = expectedVelocity(track, point);
            const auto previousVelocity = point ? expectedVelocity(track, point - 1) : Vec3{};
            const auto acceleration = (velocity - previousVelocity) / timeline.timeStep;
            if (state.position != track.points[point].position || state.velocity != velocity
                || state.acceleration != acceleration)
                fail(PathStatus::noPath, Reason::dynamics);
            if (point + 2 == count) {
                if (reservations) {
                    const auto admission = reservations->checkStep(
                        revision,
                        observed.id,
                        observed.reservationRadius,
                        {track.points[point].position + track.reservationOffset,
                         track.points[point].seconds},
                        {track.points[point].position + track.reservationOffset,
                         track.points[point].seconds});
                    if (admission.status != ReservationStatus::success)
                        fail(admission.status == ReservationStatus::stale ? PathStatus::staleVolume
                                                                          : PathStatus::noPath,
                             Reason::reservation);
                }
                continue;
            }
            if (track.points[point].seconds != timeline.tracks.front().points[point].seconds
                || track.points[point + 1].seconds
                       != timeline.tracks.front().points[point + 1].seconds)
                fail(PathStatus::invalidRequest, Reason::invalidInput);
            const auto physical = moving_formation_detail::physicalStep(
                observed.profile, state, track.points[point + 1].position, timeline.timeStep);
            if (!physical)
                fail(PathStatus::noPath, Reason::dynamics);
            const auto& next = *physical;
            const auto jerk = (next.acceleration - state.acceleration) / timeline.timeStep;
            if (!observed.terrain->permitsSegment(
                    state.position, next.position, observed.clearanceRadius))
                fail(PathStatus::noPath, Reason::terrain);
            if (reservations) {
                const auto admission = reservations->checkStep(
                    revision,
                    observed.id,
                    observed.reservationRadius,
                    {track.points[point].position + track.reservationOffset,
                     track.points[point].seconds},
                    {track.points[point + 1].position + track.reservationOffset,
                     track.points[point + 1].seconds});
                if (admission.status != ReservationStatus::success)
                    fail(admission.status == ReservationStatus::stale ? PathStatus::staleVolume
                                                                      : PathStatus::noPath,
                         Reason::reservation);
            }
            MovementCommand command;
            command.valid = true;
            command.desiredVelocity = next.velocity;
            command.desiredAcceleration = next.acceleration;
            command.desiredJerk = jerk;
            command.desiredSpeed = next.velocity.length();
            command.desiredDirection = next.velocity.normalized(0);
            command.desiredForward = next.forward;
            command.desiredUp = next.up;
            command.target = track.points.back().position;
            command.remainingDistance = distance(next.position, command.target);
            command.pathPointIndex = point + 1;
            command.reachedPathEnd = point + 3 == count;
            result.next.push_back(next);
            result.commands.push_back(command);
        }
        for (std::size_t a = 0; a < result.next.size(); ++a)
            for (std::size_t b = a + 1; b < result.next.size(); ++b) {
                if (!moving_formation_detail::separated(
                        observations[a].observed.position + observations[a].reservationOffset,
                        observations[b].observed.position + observations[b].reservationOffset,
                        result.next[a].position + observations[a].reservationOffset,
                        result.next[b].position + observations[b].reservationOffset,
                        observations[a].reservationRadius,
                        observations[b].reservationRadius))
                    fail(PathStatus::noPath, Reason::separation);
            }
        for (std::size_t member = 0; member < observations.size(); ++member)
            if (observations[member].terrain->stamp() != timeline.tracks[member].support)
                fail(PathStatus::staleVolume, Reason::terrain);
        result.nextPoint = point + (point + 2 < count ? 1 : 0);
        result.seconds = timeline.tracks.front().points[result.nextPoint].seconds;
        result.completed = result.nextPoint + 2 == count;
        result.status = PathStatus::success;
        result.failure = Reason::none;
    } catch (...) {
        moving_formation_detail::classifyCurrentFailure(result.status, result.failure);
    }
    if (result.status != PathStatus::success) {
        result.next = foundation_detail::SharedBudgetVector<MovementState>{
            foundation_detail::SharedBudgetAllocator<MovementState>{execution.memoryBudget.get()}};
        result.commands = foundation_detail::SharedBudgetVector<MovementCommand>{
            foundation_detail::SharedBudgetAllocator<MovementCommand>{
                execution.memoryBudget.get()}};
    }
    return result;
}
} // namespace beyond_the_stars
