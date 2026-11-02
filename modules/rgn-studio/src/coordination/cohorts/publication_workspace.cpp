#include "publication_workspace.h"

#include <rgn/framework/execution/cooperative_control.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/constraints/movement_state_identity.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/movement_preparation.h>
#include <rgn/motion/control/navigation_reservation_execution.h>
#include <rgn/motion/control/reserved_movement_continuation.h>
#include <rgn/motion/trajectory/motion_plan_support.h>
#include <rgn/planning/coordination/navigation_arrival_layout.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_interruption.h>
#include <rgn/planning/core/query_options.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <new>
#include <optional>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

#include <rgn_editor/actors/behavior/behavior.h>
#include <rgn_editor/actors/body.h>
#include <rgn_editor/actors/runtime/actor_state.h>
#include <rgn_editor/coordination/cohorts/cohort_publication_types.h>
#include <rgn_editor/coordination/reservations/actor_continuation.h>
#include <rgn_editor/motion_preview.h>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/scene/reservation_settings.h>

#include "../arrival/plan_preparation.h"

namespace rgn_editor::cohort_detail {
namespace {
bool sameBinding(const std::optional<NavigationReservationExecution>& a,
                 const std::optional<NavigationReservationExecution>& b) noexcept {
    return a.has_value() == b.has_value()
           && (!a
               || (a->table == b->table && a->identity == b->identity && a->revision == b->revision
                   && a->radius == b->radius && a->centerOffset == b->centerOffset));
}
bool sameSubset(const std::optional<NavigationArrivalSubset>& a,
                const std::optional<NavigationArrivalSubset>& b) noexcept {
    return a.has_value() == b.has_value()
           && (!a || (a->position == b->position && a->tolerance == b->tolerance));
}
} // namespace
Status interruption(const QueryControl& control) noexcept {
    switch (query_detail::interruptionStatus(control)) {
        case PathStatus::success:
            return Status::success;
        case PathStatus::cancelled:
            return Status::cancelled;
        case PathStatus::timedOut:
            return Status::timedOut;
        default:
            return Status::invalidRequest;
    }
}
void CohortPublicationWorkspace::captureControls(const Document& document,
                                                 const QueryControl& requested) {
    std::size_t count = requested.runtimeCancellationFlags.size();
    const auto add = [&](const QueryControl& source) {
        const auto extra = source.runtimeCancellationFlags.size();
        if (extra > std::numeric_limits<std::size_t>::max() - count
            || (source.cancellationFlag
                && extra == std::numeric_limits<std::size_t>::max() - count))
            throw foundation_detail::MemoryBudgetExceeded{};
        count += extra + (source.cancellationFlag ? 1U : 0U);
    };
    for (const auto& definition : document.actors)
        if (definition.enabled)
            add(definition.query.execution);
    add(document.avoidanceIntents.settings.execution);
    using Signal = execution_detail::CancellationSignal;
    if (count > std::numeric_limits<std::size_t>::max() / sizeof(Signal))
        throw foundation_detail::MemoryBudgetExceeded{};
    signals = memory.budget()->tryReserve(count * sizeof(Signal));
    if (!signals)
        throw foundation_detail::MemoryBudgetExceeded{};
    control.memoryBudget = memory.budget();
    control.cancellationFlag = requested.cancellationFlag;
    control.deadline = requested.deadline;
    control.runtimeCancellationFlags.reserve(count);
    control.runtimeCancellationFlags.insert(control.runtimeCancellationFlags.end(),
                                            requested.runtimeCancellationFlags.begin(),
                                            requested.runtimeCancellationFlags.end());
    const auto append = [&](const QueryControl& source) {
        control.deadline = std::min(control.deadline, source.deadline);
        if (source.cancellationFlag)
            control.runtimeCancellationFlags.push_back(source.cancellationFlag);
        control.runtimeCancellationFlags.insert(control.runtimeCancellationFlags.end(),
                                                source.runtimeCancellationFlags.begin(),
                                                source.runtimeCancellationFlags.end());
    };
    for (const auto& definition : document.actors)
        if (definition.enabled)
            append(definition.query.execution);
    append(document.avoidanceIntents.settings.execution);
}
bool CohortPublicationWorkspace::compatible(const QueryControl& other) const noexcept {
    return !other.observer && (!other.memoryBudget || other.memoryBudget == memory.budget());
}
Status CohortPublicationWorkspace::captureSource(const Document& document,
                                                 const ActorState& actor,
                                                 std::size_t i,
                                                 bool requireRest) {
    const auto& definition = document.actors[i];
    auto& source = sources.emplace_back();
    source.enabled = definition.enabled;
    if (!source.enabled)
        return Status::success;
    if (actor.actions || actor.model || definition.traffic.enabled
        || !compatible(definition.query.execution) || !definition.behavior.points.empty()
        || (definition.behavior.kind != BehaviorKind::once
            && definition.behavior.kind != BehaviorKind::idle)
        || actor.targets.size() > 1 || (!actor.targets.empty() && actor.targetIndex != 0)
        || actor.routeRevision > std::numeric_limits<std::uint64_t>::max() - 2)
        return Status::unsupportedPlan;
    source.initial = actor.physicalMovementObservation();
    if (!source.initial.valid()
        || (requireRest
            && (source.initial.velocity != Vec3{} || source.initial.acceleration != Vec3{})))
        return Status::unsupportedPlan;
    source.revision = actor.routeRevision;
    source.offset = actor.avoidanceOffset;
    source.targets = actor.targets.size();
    source.targetIndex = actor.targetIndex;
    if (source.targets)
        source.goal = actor.targets.front();
    source.subset = actor.arrivalSubset;
    source.binding = actor.reservation;
    source.provider = actor.groundProvider;
    source.runnable = actor.runnable;
    source.arrived = actor.arrived;
    source.parked = actor.parked;
    source.body = definition.body;
    source.radius = definition.profile.radius;
    source.height = definition.profile.height;
    if (!std::isfinite(source.radius) || source.radius <= 0 || !std::isfinite(source.height)
        || source.height <= 0 || (source.body != BodyKind::capsule && source.body != BodyKind::box))
        return Status::invalidRequest;
    source.bodyRadius =
        bodyEnclosingRadius(source.body, source.radius, source.height, source.radius);
    const auto* plan = actor.controller.motionPlan();
    if (plan) {
        source.path = plan->sharedPath();
        source.terrain = motion_detail::MotionPlanSupportAccess::retain(*plan);
    }
    return Status::success;
}
Status CohortPublicationWorkspace::stageController(const PreparedMovementController& candidate,
                                                   Staged& work) const {
    if (arrival_detail::admitArrivalIdentifiers(
            candidate.controller()->agent(), work.replacement, memory.budget())
        != PathStatus::success)
        return Status::budgetExceeded;
    work.replacement.controller = snapshotMotionController(*candidate.controller());
    if (!work.replacement.controller)
        return Status::unsupportedPlan;
    work.replacement.preview =
        captureMotionPreview(work.replacement.controller->motionPlan(), memory.budget());
    return Status::success;
}
void CohortPublicationWorkspace::captureExecution(ActorCohortPublicationInfo& info,
                                                  float timeStep,
                                                  float trackingMargin,
                                                  std::optional<CohortPreparationWork> handoff) {
    std::pmr::vector<PreparedActorContinuationMember> members(memory.get());
    try {
        members.reserve(staged.size());
        for (const auto& work : staged) {
            const auto& source = sources[work.index];
            members.push_back({work.index,
                               {source.candidate ? &*work.replacement.controller : nullptr,
                                *work.binding,
                                source.initial,
                                source.revision + (source.candidate ? 2 : 1)},
                               source.candidate ? std::nullopt : std::optional<float>{0.F}});
        }
    } catch (const std::bad_alloc&) {
        info.execution = MovementContinuationStatus::budgetExceeded;
        return;
    } catch (const std::length_error&) {
        info.execution = MovementContinuationStatus::budgetExceeded;
        return;
    }
    const auto captured = capturePreparedReservedActorContinuation(
        members, sources.size(), table, timeStep, holdSeconds, trackingMargin, control, handoff);
    info.execution = captured.status;
    execution = captured.value;
}
bool CohortPublicationWorkspace::currentSources(const Document& document,
                                                std::span<const ActorState> actors,
                                                double now) const noexcept {
    // Parent inspection is itself a callback-capable boundary. The common
    // publication gate polls controls again AFTER this complete read-set check,
    // before any swap. O(M) plain comparisons plus the parent's existing read
    // cost; no renewal, advance or reclamation of the old occupation.
    if (inheritedExecution
        && inheritedExecution->restedHandoff(actors, now).status
               != MovementContinuationStatus::ready)
        return false;
    if (document.revision != revision || actors.size() != sources.size()
        || document.actors.size() != sources.size() || now != seconds
        || document.reservationRecovery.goalHoldSeconds != holdSeconds)
        return false;
    const auto settings = reservationSettings(document);
    if (!settings || settings->maximumAgents != tableSettings->maximumAgents
        || settings->maximumPoints != tableSettings->maximumPoints
        || settings->maximumDelaySteps != tableSettings->maximumDelaySteps
        || settings->delayStepSeconds != tableSettings->delayStepSeconds)
        return false;
    for (std::size_t i = 0; i < sources.size(); ++i) {
        const auto& source = sources[i];
        const auto& actor = actors[i];
        const auto& definition = document.actors[i];
        if (definition.enabled != source.enabled)
            return false;
        if (!source.enabled)
            continue;
        const auto* plan = actor.controller.motionPlan();
        if (actor.actions || actor.model || actor.routeRevision != source.revision
            || actor.groundProvider != source.provider || actor.avoidanceOffset != source.offset
            || actor.runnable != source.runnable || actor.arrived != source.arrived
            || actor.parked != source.parked || actor.targets.size() != source.targets
            || actor.targetIndex != source.targetIndex
            || (source.targets && actor.targets.front() != source.goal)
            || !sameSubset(actor.arrivalSubset, source.subset)
            || !sameBinding(actor.reservation, source.binding)
            || (plan ? plan->sharedPath() : nullptr) != source.path
            || (plan ? plan->constraint() : nullptr) != source.terrain.get()
            || definition.body != source.body || definition.profile.radius != source.radius
            || definition.profile.height != source.height
            || !motion_detail::identicalMovementState(actor.physicalMovementObservation(),
                                                      source.initial))
            return false;
    }
    return true;
}
void CohortPublicationWorkspace::commit(std::span<ActorState> actors,
                                        bool markStationaryGuidance) noexcept {
    static_assert(std::is_nothrow_swappable_v<MovementController>);
    for (auto& work : staged) {
        auto& actor = actors[work.index];
        if (sources[work.index].candidate) {
            using std::swap;
            swap(actor.controller, *work.replacement.controller);
            swap(actor.endpointControllerStorage, work.replacement.identifiers);
            actor.preview.swap(work.replacement.preview);
            ++actor.routeRevision;
            if (markStationaryGuidance)
                actor.stationaryGuided = true;
            actor.runnable = true;
            actor.executionProgress.reset();
        }
        actor.reservedPoints.swap(work.points);
        actor.reservation.swap(work.binding);
    }
    // A slots/M enabled replacements/P occupation knots: O(A) plain guards
    // then O(M) nonthrowing swaps, O(1) auxiliary space. No physical state,
    // target, terminal flag, callback, allocation or reclamation is changed.
    // Old/new payloads coexist until the transaction dies AFTER the caller
    // installs table/execution. Native/table work and destruction are separate.
    published = true;
}
} // namespace rgn_editor::cohort_detail
