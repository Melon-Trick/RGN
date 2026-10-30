#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/movement_preparation.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/control/reserved_movement_continuation.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <limits>
#include <memory>
#include <new>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include <rgn_editor/actors/runtime/actor_state.h>
#include <rgn_editor/coordination/cohorts/braking_cohort.h>
#include <rgn_editor/coordination/cohorts/cohort_publication_types.h>
#include <rgn_editor/coordination/reservations/actor_continuation.h>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/scene/reservation_settings.h>

#include "../arrival/plan_preparation.h"
#include "publication_workspace.h"

namespace rgn_editor {
namespace {
using namespace rgn;
using cohort_detail::Status;
struct BrakingMember {
    std::size_t index{};
    arrival_detail::PreparedArrivalPlan input;
    TrajectoryConstraintStamp expected;
    PreparedMovementController forecast;
};
/// View of real prepared native forecasts plus one logical common-horizon hold.
/// Reads are O(1), nonallocating and never invoke a host oracle. Native controllers
/// and their raw points stay owned by members through the entire staging operation.
struct BrakingTrajectories {
    std::span<const BrakingMember> members;
    double end;
    PreparedMovementController candidate(std::size_t i) const noexcept {
        return members[i].forecast;
    }
    std::size_t pointCount(std::size_t i) const noexcept {
        return members[i].forecast.pointCount() + 1;
    }
    std::optional<NavigationTimedPoint> point(std::size_t i, std::size_t p) const noexcept {
        const auto& prepared = members[i].forecast;
        const auto count = prepared.pointCount();
        if (p < count)
            return prepared.point(p);
        if (p == count && count)
            return NavigationTimedPoint{prepared.point(count - 1)->position, end};
        return std::nullopt;
    }
};
static_assert(cohort_detail::PreparedCohortTrajectories<BrakingTrajectories>);
} // namespace
struct PreparedBrakingActorCohort::Implementation : cohort_detail::CohortPublicationWorkspace {
    std::pmr::vector<BrakingMember> members;
    std::size_t maximumSteps{};
    float timeStep{}, trackingMargin{};
    explicit Implementation(std::shared_ptr<RetainedMemoryBudget> budget)
        : CohortPublicationWorkspace(std::move(budget)), members(memory.get()) {}

    Status captureMember(const Document& document, const ActorState& actor, std::size_t index) {
        const auto status = captureSource(document, actor, index, false);
        if (status != Status::success)
            return status;
        auto& source = sources.back();
        if (!source.enabled)
            return Status::success;
        if (source.binding)
            return Status::unsupportedPlan;
        if (!source.targets || source.arrived) {
            return source.initial.velocity == Vec3{} && source.initial.acceleration == Vec3{}
                       ? Status::success
                       : Status::unsupportedPlan;
        }
        const auto* plan = actor.controller.motionPlan();
        if (source.parked || !source.runnable || !plan || !source.terrain
            || !plan->constraintStamp())
            return Status::unsupportedPlan;
        source.bodyRadius = std::max(source.bodyRadius, actor.controller.agent().radius);
        source.candidate = members.size();
        auto& member = members.emplace_back();
        member.index = index;
        member.expected = *plan->constraintStamp();
        if (arrival_detail::admitArrivalIdentifiers(
                actor.controller.agent(), member.input, memory.budget())
            != PathStatus::success)
            return Status::budgetExceeded;
        member.input.controller = snapshotMotionController(actor.controller);
        return member.input.controller ? Status::success : Status::unsupportedPlan;
    }
    Status capture(const Document& document,
                   std::span<const ActorState> actors,
                   double now,
                   float step,
                   const QueryControl& requested) {
        if (actors.empty() || actors.size() != document.actors.size() || !std::isfinite(now)
            || !compatible(requested) || !compatible(document.avoidanceIntents.settings.execution)
            || document.trafficEnabled || document.groupTraffic.enabled
            || (document.formation.enabled && document.formation.moving))
            return Status::unsupportedPlan;
        revision = document.revision;
        seconds = now;
        timeStep = step;
        maximumSteps = document.reservationRecovery.maximumSteps;
        trackingMargin = document.reservationRecovery.trackingMargin;
        holdSeconds = document.reservationRecovery.goalHoldSeconds;
        tableSettings = reservationSettings(document);
        const auto settings = NavigationMotionScheduleSettings{}
                                  .start(now)
                                  .step(step)
                                  .steps(maximumSteps)
                                  .hold(0)
                                  .brake();
        if (!tableSettings || !settings.valid() || !std::isfinite(trackingMargin)
            || trackingMargin < 0 || !std::isfinite(holdSeconds) || holdSeconds < step)
            return Status::invalidRequest;
        const auto count = std::ranges::count_if(
            document.actors, [](const auto& definition) { return definition.enabled; });
        if (static_cast<std::size_t>(count) > tableSettings->maximumAgents)
            return Status::budgetExceeded;
        // A slots, M controlled members, I identifiers: O(A+M+I) capture, with
        // O(A+M+I) admitted storage. Immutable geometry/support is shared. All
        // source controllers are copied before ANY forecasting callback, rather
        // than borrowing later actors across an earlier member's world query.
        // Snapshot internals, allocation/reclamation and native forecasts have
        // their own costs; no asymptotic speedup or process/RSS bound is claimed.
        sources.reserve(actors.size());
        members.reserve(actors.size());
        for (std::size_t i = 0; i < actors.size(); ++i) {
            const auto status = captureMember(document, actors[i], i);
            if (status != Status::success)
                return status;
        }
        captureControls(document, requested);
        return members.empty() ? Status::invalidRequest : cohort_detail::interruption(control);
    }
    // Member forecasts contain physical motion only: zero is the additive hold
    // identity. BrakingTrajectories appends exactly one configured common hold
    // after the latest native stop; it does not replace or shorten that grant.
    Status prepare(BrakingActorCohortInfo& info) {
        double end = seconds;
        for (auto& member : members) {
            info.failedActor = member.index;
            const auto& input = *member.input.controller;
            const std::array modes{input.predictionMode()};
            const auto settings = NavigationMotionScheduleSettings{}
                                      .start(seconds)
                                      .step(timeStep)
                                      .steps(maximumSteps)
                                      .hold(0)
                                      .offset(sources[member.index].offset)
                                      .brake();
            member.forecast = prepareMovementController(
                input, sources[member.index].initial, modes, settings, control);
            const auto& work = member.forecast.diagnostics();
            if (work.physicalSteps > std::numeric_limits<std::size_t>::max() - info.physicalSteps
                || work.attempts > std::numeric_limits<std::size_t>::max() - info.attempts)
                return Status::budgetExceeded;
            info.physicalSteps += work.physicalSteps;
            info.attempts += work.attempts;
            if (!member.forecast)
                return work.status;
            end = std::max(end, member.forecast.point(member.forecast.pointCount() - 1)->seconds);
        }
        info.failedActor = std::numeric_limits<std::size_t>::max();
        info.endSeconds = end + holdSeconds;
        if (!std::isfinite(info.endSeconds) || info.endSeconds <= end)
            return Status::invalidRequest;
        return Status::success;
    }
    Status sourceStatus() const {
        for (const auto& member : members) {
            const auto state = cohort_detail::interruption(control);
            if (state != Status::success)
                return state;
            if (sources[member.index].terrain->stamp() != member.expected)
                return Status::staleSource;
        }
        return cohort_detail::interruption(control);
    }
    bool current(const Document& document,
                 std::span<const ActorState> actors,
                 double now) const noexcept {
        return document.reservationRecovery.maximumSteps == maximumSteps
               && document.reservationRecovery.trackingMargin == trackingMargin
               && currentSources(document, actors, now);
    }
};

PreparedBrakingActorCohort prepareInitialBrakingActorCohort(const Document& document,
                                                            std::span<const ActorState> actors,
                                                            double seconds,
                                                            float timeStep,
                                                            const QueryControl& control) {
    PreparedBrakingActorCohort result;
    auto& info = result.info_;
    info.requested = true;
    info.beginSeconds = seconds;
    info.timeStep = timeStep;
    info.maximumStepsPerActor = document.reservationRecovery.maximumSteps;
    info.trackingMargin = document.reservationRecovery.trackingMargin;
    if (!control.memoryBudget)
        return result;
    std::shared_ptr<PreparedBrakingActorCohort::Implementation> owner;
    try {
        owner = std::allocate_shared<PreparedBrakingActorCohort::Implementation>(
            foundation_detail::SharedBudgetAllocator<PreparedBrakingActorCohort::Implementation>(
                control.memoryBudget.get()),
            control.memoryBudget);
        info.status = owner->capture(document, actors, seconds, timeStep, control);
        info.members = owner->members.size();
        info.deadlineEnabled =
            owner->control.deadline != std::chrono::steady_clock::time_point::max();
    } catch (const std::bad_alloc&) {
        info.status = Status::budgetExceeded;
        return result;
    } catch (const std::length_error&) {
        info.status = Status::budgetExceeded;
        return result;
    }
    if (info.status != Status::success)
        return result;
    // Foreign forecast/stamp callbacks stay outside private allocation translation.
    info.status = owner->prepare(info);
    if (info.status != Status::success)
        return result;
    try {
        info.status = owner->stage(info,
                                   BrakingTrajectories{owner->members, info.endSeconds},
                                   info.endSeconds,
                                   owner->trackingMargin);
    } catch (const std::bad_alloc&) {
        info.status = Status::budgetExceeded;
        return result;
    } catch (const std::length_error&) {
        info.status = Status::budgetExceeded;
        return result;
    }
    if (info.status != Status::success)
        return result;
    owner->captureExecution(info,
                            owner->timeStep,
                            owner->trackingMargin,
                            CohortPreparationWork{info.physicalSteps, 0, 0});
    if (!owner->execution) {
        switch (info.execution) {
            case MovementContinuationStatus::budgetExceeded:
                info.status = Status::budgetExceeded;
                break;
            case MovementContinuationStatus::cancelled:
                info.status = Status::cancelled;
                break;
            case MovementContinuationStatus::timedOut:
                info.status = Status::timedOut;
                break;
            case MovementContinuationStatus::stale:
                info.status = Status::staleSource;
                break;
            default:
                info.status = Status::unsupportedPlan;
                break;
        }
        return result;
    }
    result.implementation_ = std::move(owner);
    return result;
}
PublishedActorCohort PreparedBrakingActorCohort::publish(const Document& document,
                                                         std::span<ActorState> actors,
                                                         double seconds) {
    if (!implementation_ || implementation_->busy || implementation_->published)
        return {};
    auto& owner = *implementation_;
    owner.busy = true;
    try {
        info_.status = owner.sourceStatus();
        if (info_.status == Status::success && !owner.current(document, actors, seconds))
            info_.status = Status::staleSource;
        if (info_.status != Status::success) {
            owner.busy = false;
            implementation_.reset();
            return {};
        }
        owner.commit(actors, false);
        info_.published = true;
        owner.busy = false;
        return {owner.table, owner.execution};
    } catch (...) {
        owner.busy = false;
        throw;
    }
}
} // namespace rgn_editor
