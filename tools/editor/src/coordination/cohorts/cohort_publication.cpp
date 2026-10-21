#include <rgn/framework/memory/owned_budget_memory_resource.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/control/movement_preparation.h>
#include <rgn/motion/control/navigation_stationary_ground.h>
#include <rgn/motion/control/reserved_movement_continuation.h>
#include <rgn/motion/control/schedule/controller_preparation_access.h>
#include <rgn/motion/control/stationary_cohort_preparation.h>
#include <rgn/motion/trajectory/motion_plan_support.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/planning/coordination/navigation_arrival_layout.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/incremental/navigation_compute_backend.h>
#include <rgn/planning/incremental/navigation_incremental_routes.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <new>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include <rgn_editor/actors/behavior/behavior.h>
#include <rgn_editor/actors/body.h>
#include <rgn_editor/actors/runtime/actor_state.h>
#include <rgn_editor/coordination/cohorts/cohort_publication.h>
#include <rgn_editor/coordination/cohorts/cohort_publication_types.h>
#include <rgn_editor/coordination/reservations/actor_continuation.h>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/scene/reservation_settings.h>

#include "../arrival/plan_preparation.h"
#include "publication_workspace.h"

namespace rgn_editor {
namespace {
using namespace rgn;
using Status = MovementPreparationStatus;
using cohort_detail::interruption;
} // namespace
struct PreparedStationaryActorCohort::Implementation : cohort_detail::CohortPublicationWorkspace {
    std::pmr::vector<StationaryGroundCohortMember> requests;
    std::pmr::vector<NavigationStationaryGroundBody> fixed;
    PreparedStationaryGroundCohort native;
    std::optional<NavigationIncrementalSettings> routing;
    StationaryVisibilityPolicy visibility;
    std::size_t pairChecks{};
    explicit Implementation(std::shared_ptr<RetainedMemoryBudget> budget)
        : CohortPublicationWorkspace(std::move(budget)), requests(memory.get()),
          fixed(memory.get()) {}

    bool current(const Document& document,
                 std::span<const ActorState> actors,
                 double now) const noexcept {
        return document.arrivalPlacement.guidanceRouting == routing
               && document.arrivalPlacement.guidanceVisibilityPolicy == visibility
               && document.arrivalPlacement.guidancePairChecks == pairChecks
               && CohortPublicationWorkspace::currentSources(document, actors, now);
    }
    // Capture one physical member without callbacks or host mutation. Disabled
    // slots retain their identity; fixed members and movable requests stay distinct.
    Status captureActor(const Document& document,
                        const ActorState& actor,
                        std::size_t i,
                        std::span<const MovementPredictionMode> modes) {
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
        if (!source.initial.valid() || source.initial.velocity != Vec3{}
            || source.initial.acceleration != Vec3{})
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
            || source.height <= 0
            || (source.body != BodyKind::capsule && source.body != BodyKind::box))
            return Status::invalidRequest;
        source.bodyRadius =
            bodyEnclosingRadius(source.body, source.radius, source.height, source.radius);
        const auto* plan = actor.controller.motionPlan();
        if (plan) {
            source.path = plan->sharedPath();
            source.terrain = motion_detail::MotionPlanSupportAccess::retain(*plan);
        }
        if (!source.targets || source.arrived) {
            fixed.push_back({source.initial.position, {}, {}, source.offset, source.bodyRadius});
            return Status::success;
        }
        if (source.parked || !plan || !source.terrain || !source.provider
            || !definition.capabilities.walk
            || definition.navigationDomain != navigation_domains::ground
            || !arrival_detail::supportsSourceQuery(definition.query))
            return Status::unsupportedPlan;
        const auto stamp = plan->constraintStamp();
        if (!stamp)
            return Status::unsupportedPlan;
        source.bodyRadius = std::max(source.bodyRadius, actor.controller.agent().radius);
        source.candidate = requests.size();
        const auto precision =
            source.subset ? source.subset->tolerance
                          : motion_detail::ControllerPreparationAccess::settings(actor.controller)
                                .effectiveArrivalTolerance();
        requests.push_back(
            {.identity = i + 1,
             .revision = source.revision + 1,
             .configuration = actor.controller,
             .terrain = source.terrain,
             .expectedSource = *stamp,
             .initial = source.initial,
             .centerOffset = source.offset,
             .target = source.subset ? source.subset->position : source.goal,
             .bodyRadius = source.bodyRadius,
             .clearanceRadius = plan->clearanceRadius(),
             .arrivalPrecision = precision,
             .routing = document.arrivalPlacement.stationaryRouting(definition.incremental),
             .visibility = visibility,
             .maximumPairChecks = pairChecks,
             .modes = modes,
             .execution = definition.query.execution});
        return Status::success;
    }
    Status capture(const Document& document,
                   std::span<const ActorState> actors,
                   double now,
                   const StationaryCohortGrant& grant,
                   std::span<const MovementPredictionMode> modes,
                   const QueryControl& requested) {
        if (actors.empty() || actors.size() != document.actors.size() || !compatible(requested)
            || !compatible(document.avoidanceIntents.settings.execution) || !std::isfinite(now)
            || grant.forecast.startSeconds != now || modes.empty() || document.trafficEnabled
            || document.groupTraffic.enabled
            || (document.formation.enabled && document.formation.moving))
            return Status::unsupportedPlan;
        revision = document.revision;
        seconds = now;
        routing = document.arrivalPlacement.guidanceRouting;
        visibility = document.arrivalPlacement.guidanceVisibilityPolicy;
        pairChecks = document.arrivalPlacement.guidancePairChecks;
        holdSeconds = document.reservationRecovery.goalHoldSeconds;
        tableSettings = reservationSettings(document);
        if (!tableSettings || !std::isfinite(holdSeconds) || holdSeconds < grant.forecast.timeStep)
            return Status::invalidRequest;
        // A host slots, M movers, B fixed bodies and F cancellation slots:
        // O(A+M+B+F) metadata capture with admitted storage of that order. Source
        // paths/support are shared, not cloned. All host values are captured
        // before any world callback; native ordering/search/certification and
        // controller/geometry/allocator/reclamation costs remain separate.
        sources.reserve(actors.size());
        requests.reserve(actors.size());
        fixed.reserve(actors.size());
        for (std::size_t i = 0; i < actors.size(); ++i) {
            const auto status = captureActor(document, actors[i], i, modes);
            if (status != Status::success)
                return status;
        }
        captureControls(document, requested);
        return requests.empty() ? Status::invalidRequest : interruption(control);
    }
};
PreparedStationaryActorCohort
prepareStationaryActorCohort(const Document& document,
                             std::span<const ActorState> actors,
                             double seconds,
                             const StationaryCohortGrant& grant,
                             std::span<const MovementPredictionMode> modes,
                             const QueryControl& execution) {
    PreparedStationaryActorCohort result;
    result.info_.requestedGrant = grant;
    if (!execution.memoryBudget || !grant.maximumBodies || !grant.maximumOrders
        || !grant.maximumCertificateChecks)
        return result;
    std::shared_ptr<PreparedStationaryActorCohort::Implementation> owner;
    try {
        owner = std::allocate_shared<PreparedStationaryActorCohort::Implementation>(
            foundation_detail::SharedBudgetAllocator<PreparedStationaryActorCohort::Implementation>(
                execution.memoryBudget.get()),
            execution.memoryBudget);
        result.info_.status = owner->capture(document, actors, seconds, grant, modes, execution);
        result.info_.deadlineEnabled =
            owner->control.deadline != std::chrono::steady_clock::time_point::max();
    } catch (const std::bad_alloc&) {
        result.info_.status = Status::budgetExceeded;
        return result;
    } catch (const std::length_error&) {
        result.info_.status = Status::budgetExceeded;
        return result;
    }
    if (result.info_.status != Status::success)
        return result;
    // Foreign callbacks are deliberately outside allocation-error translation.
    try {
        owner->native =
            prepareStationaryGroundCohort(owner->requests, owner->fixed, grant, owner->control);
    } catch (const NavigationComputeNotSupported&) {
        result.info_.status = Status::unsupportedPlan;
        return result;
    }
    result.info_.preparation = owner->native.info();
    result.info_.status = owner->native.info().status;
    if (!owner->native)
        return result;
    // Both publication and execution consume the immutable native receipt.
    // Re-reading caller-owned grant fields after a source callback could weaken
    // the certified padding or select a different clock from the actual forecast.
    const auto preparedGrant = *owner->native.grant();
    try {
        result.info_.status = owner->stage(result.info_,
                                           owner->native,
                                           owner->native.info().endSeconds,
                                           preparedGrant.trackingMargin);
    } catch (const std::bad_alloc&) {
        result.info_.status = Status::budgetExceeded;
        return result;
    } catch (const std::length_error&) {
        result.info_.status = Status::budgetExceeded;
        return result;
    }
    if (result.info_.status != Status::success)
        return result;
    owner->captureExecution(
        result.info_, preparedGrant.forecast.timeStep, preparedGrant.trackingMargin);
    if (!owner->execution) {
        switch (result.info_.execution) {
            case MovementContinuationStatus::budgetExceeded:
                result.info_.status = Status::budgetExceeded;
                break;
            case MovementContinuationStatus::cancelled:
                result.info_.status = Status::cancelled;
                break;
            case MovementContinuationStatus::timedOut:
                result.info_.status = Status::timedOut;
                break;
            case MovementContinuationStatus::stale:
                result.info_.status = Status::staleSource;
                break;
            case MovementContinuationStatus::invalidRequest:
                result.info_.status = Status::invalidRequest;
                break;
            default:
                result.info_.status = Status::unsupportedPlan;
                break;
        }
        return result;
    }
    result.implementation_ = std::move(owner);
    return result;
}
PublishedActorCohort PreparedStationaryActorCohort::publish(const Document& document,
                                                            std::span<ActorState> actors,
                                                            double seconds) {
    if (!implementation_ || implementation_->busy || implementation_->published)
        return {};
    auto& owner = *implementation_;
    owner.busy = true;
    try {
        info_.status = owner.native.sourceStatus();
        if (info_.status == Status::success)
            info_.status = interruption(owner.control);
        if (info_.status == Status::success && !owner.current(document, actors, seconds))
            info_.status = Status::staleSource;
        if (info_.status != Status::success) {
            owner.busy = false;
            implementation_.reset();
            return {};
        }
        owner.commit(actors, true);
        info_.published = true;
        owner.busy = false;
        return {owner.table, owner.execution};
    } catch (...) {
        owner.busy = false;
        throw;
    }
}
} // namespace rgn_editor
