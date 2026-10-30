#include <rgn/engine/session/navigation_service.h>
#include <rgn/engine/session/navigation_service_state.h>
#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/motion_plan_support.h>
#include <rgn/planning/core/query_interruption.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <new>
#include <span>
#include <stdexcept>
#include <utility>

#include "rgn/motion/actions/navigation_action_system.h"
#include "rgn/motion/control/navigation_moving_formation.h"
#include "rgn/motion/control/navigation_reservation_recovery.h"
#include "rgn/navigation/foundation/navigation_transform.h"
#include "rgn/planning/coordination/navigation_reservations.h"
#include "rgn/planning/core/navigation_pathing_types.h"
#include "rgn/planning/core/query_options.h"

namespace rgn {
using foundation_detail::SharedBudgetAllocator;
using foundation_detail::SharedBudgetVector;
struct NavigationServiceMovingFormation::Implementation {
    struct Member {
        NavigationAgentHandle handle;
        NavigationMoveRequestId request;
    };
    explicit Implementation(const RetainedMemoryBudget* budget)
        : timeline(budget), members(SharedBudgetAllocator<Member>{budget}),
          agents(SharedBudgetAllocator<NavigationMovingFormationAgent>{budget}) {}
    NavigationMovingFormationResult timeline;
    SharedBudgetVector<Member> members;
    SharedBudgetVector<NavigationMovingFormationAgent> agents;
    std::shared_ptr<const NavigationReservations> table;
    std::uint64_t revision{};
    std::size_t point{};
};
const NavigationMovingFormationResult& NavigationServiceMovingFormation::timeline() const noexcept {
    return implementation_ ? implementation_->timeline : failure_;
}
std::size_t NavigationServiceMovingFormation::point() const noexcept {
    return implementation_ ? implementation_->point : 0;
}
NavigationServiceMovingFormation NavigationService::prepareMovingFormation(
    NavigationReservations& table,
    std::span<const NavigationReservationObservation<NavigationAgentHandle>> observations,
    std::span<const NavigationTransform> guide,
    const NavigationMovingFormationSettings& settings,
    const QueryControl& execution) {
    NavigationServiceMovingFormation result;
    if (!implementation_ || implementation_->playbackSnapshot || observations.empty())
        return result;
    auto control = execution;
    if (!control.memoryBudget && implementation_->retainedBudget)
        control.memoryBudget = implementation_->retainedBudget;
    try {
        using Program = NavigationServiceMovingFormation::Implementation;
        result.implementation_ = std::allocate_shared<Program>(
            SharedBudgetAllocator<Program>{control.memoryBudget.get()}, control.memoryBudget.get());
        auto& program = *result.implementation_;
        program.members.reserve(observations.size());
        program.agents.reserve(observations.size());
        for (const auto& observation : observations) {
            const auto* agent = implementation_->resolve(observation.agent);
            if (!agent || observation.dynamics || observation.actionPrediction
                || agent->observation.noLocomotion || agent->actionExecution || !agent->plan
                || agent->plan->segmentCount() != 1 || agent->plan->departure(0)
                || agent->state != NavigationServiceState::followingPath
                || !agent->reservationExecution
                || agent->reservationExecution->table.get() != &table)
                return result;
            if (!implementation_->remainingRouteCurrent(*agent, 0)) {
                program.timeline.status = PathStatus::staleVolume;
                program.timeline.failure = NavigationMovingFormationFailure::terrain;
                return result;
            }
            const auto& gate = *agent->reservationExecution;
            if (program.table && program.revision != gate.revision)
                return result;
            program.table = gate.table;
            program.revision = gate.revision;
            for (const auto& member : program.members)
                if (member.handle == observation.agent)
                    return result;
            // Borrow/copy the admitted leaf with O(1) local storage, then retain
            // only its support: O(D) for D singleton wrappers (normally a leaf).
            // Remove one allocated facade per member and P+C pinned source/curve
            // bytes after cancellation/replan. O(n+I) group/profile buffers (I copied
            // identifiers), request
            // guards, terrain ownership and forecast work are unchanged. Allocator,
            // shared-reference and eventual destruction latency remain separate.
            const auto plan = *agent->plan->segment(0);
            auto constraint = motion_detail::MotionPlanSupportAccess::retain(plan);
            const auto clearance = plan.clearanceRadius();
            if (!constraint)
                return result;
            program.members.push_back({observation.agent, agent->request});
            program.agents.push_back(
                {gate.identity,
                 agent->profile,
                 observation.observed,
                 std::move(constraint),
                 clearance,
                 gate.radius,
                 gate.centerOffset});
        }
        if (settings.schedule.startSeconds != table.info().seconds)
            return result;
        program.timeline = buildMovingFormation(program.agents, guide, settings, control);
        if (program.timeline.status != PathStatus::success)
            return result;
        for (const auto& member : program.members) {
            const auto* agent = implementation_->resolve(member.handle);
            if (!agent || agent->request != member.request
                || !implementation_->remainingRouteCurrent(*agent, 0)) {
                program.timeline.status = PathStatus::staleVolume;
                program.timeline.failure = NavigationMovingFormationFailure::terrain;
                return result;
            }
        }
        const auto interrupted = query_detail::interruptionStatus(control);
        if (interrupted != PathStatus::success) {
            program.timeline.status = interrupted;
            program.timeline.failure = NavigationMovingFormationFailure::interrupted;
            return result;
        }
        program.timeline.admission =
            reserveMovingFormation(table, program.revision, program.timeline, control);
        if (program.timeline.admission.status != ReservationStatus::success) {
            program.timeline.status =
                program.timeline.admission.status == ReservationStatus::stale
                    ? PathStatus::staleVolume
                : program.timeline.admission.status == ReservationStatus::budgetExceeded
                    ? PathStatus::budgetExceeded
                    : PathStatus::noPath;
            program.timeline.failure = NavigationMovingFormationFailure::reservation;
            return result;
        }
        // All retained storage precedes admission. Shared-pointer installation cannot allocate.
        for (const auto& member : program.members) {
            auto* agent = implementation_->resolve(member.handle);
            // Admission cannot mutate this single-owner service's registry.
            // Make the validated-handle invariant explicit at the dereference.
            if (!agent) {
                program.timeline.status = PathStatus::staleVolume;
                program.timeline.failure = NavigationMovingFormationFailure::terrain;
                return result;
            }
            agent->formationExecution = result.implementation_;
            agent->destination =
                program.timeline.tracks[static_cast<std::size_t>(&member - program.members.data())]
                    .points.back()
                    .position;
        }
    } catch (const std::bad_alloc&) {
        result.failure_.status = PathStatus::budgetExceeded;
        result.failure_.failure = NavigationMovingFormationFailure::interrupted;
        if (result.implementation_) {
            result.implementation_->timeline.status = PathStatus::budgetExceeded;
            result.implementation_->timeline.failure =
                NavigationMovingFormationFailure::interrupted;
        }
    } catch (const std::length_error&) {
        result.failure_.status = PathStatus::budgetExceeded;
        result.failure_.failure = NavigationMovingFormationFailure::interrupted;
        if (result.implementation_) {
            result.implementation_->timeline.status = PathStatus::budgetExceeded;
            result.implementation_->timeline.failure =
                NavigationMovingFormationFailure::interrupted;
        }
    }
    return result;
}
NavigationMovingFormationStep NavigationService::updateMovingFormation(
    NavigationServiceMovingFormation& formation,
    std::span<const NavigationReservationObservation<NavigationAgentHandle>> observations,
    const QueryControl& execution) {
    NavigationMovingFormationStep invalid(execution.memoryBudget.get());
    if (!implementation_ || !formation.implementation_)
        return invalid;
    auto& program = *formation.implementation_;
    if (program.timeline.status != PathStatus::success
        || observations.size() != program.members.size())
        return invalid;
    const auto& clock = program.timeline.tracks.front().points[program.point];
    if (program.table->info().seconds != clock.seconds) {
        invalid.failure = NavigationMovingFormationFailure::reservation;
        return invalid;
    }
    for (std::size_t index = 0; index < observations.size(); ++index) {
        const auto& member = program.members[index];
        const auto& observation = observations[index];
        const auto* agent = implementation_->resolve(member.handle);
        if (observation.agent != member.handle || observation.dynamics
            || observation.actionPrediction || !agent || agent->request != member.request
            || agent->formationExecution != formation.implementation_
            || !agent->reservationExecution || agent->reservationExecution->table != program.table
            || agent->reservationExecution->identity != program.agents[index].id
            || agent->reservationExecution->radius != program.agents[index].reservationRadius
            || agent->reservationExecution->centerOffset != program.agents[index].reservationOffset
            || agent->reservationExecution->revision != program.revision)
            return invalid;
        if (!implementation_->remainingRouteCurrent(*agent, 0)) {
            invalid.status = PathStatus::staleVolume;
            invalid.failure = NavigationMovingFormationFailure::terrain;
            return invalid;
        }
        program.agents[index].observed = observation.observed;
    }
    auto control = execution;
    if (!control.memoryBudget && implementation_->retainedBudget)
        control.memoryBudget = implementation_->retainedBudget;
    auto step = rgn::stepMovingFormation(program.timeline,
                                         program.agents,
                                         program.point,
                                         program.table.get(),
                                         program.revision,
                                         control);
    if (step.status != PathStatus::success)
        return step;
    program.point = step.nextPoint;
    for (const auto& member : program.members) {
        auto* agent = implementation_->resolve(member.handle);
        agent->state = step.completed ? NavigationServiceState::succeeded
                                      : NavigationServiceState::followingPath;
        agent->pathStatus = PathStatus::success;
    }
    return step;
}
} // namespace rgn
