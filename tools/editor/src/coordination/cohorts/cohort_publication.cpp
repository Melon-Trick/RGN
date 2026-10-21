#include <rgn/framework/execution/cooperative_control.h>
#include <rgn/framework/memory/owned_budget_memory_resource.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/motion/constraints/movement_state_identity.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/control/movement_preparation.h>
#include <rgn/motion/control/navigation_reservation_execution.h>
#include <rgn/motion/control/navigation_stationary_ground.h>
#include <rgn/motion/control/reserved_movement_continuation.h>
#include <rgn/motion/control/schedule/controller_preparation_access.h>
#include <rgn/motion/control/stationary_cohort_preparation.h>
#include <rgn/motion/trajectory/motion_plan_support.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/planning/coordination/navigation_arrival_layout.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_interruption.h>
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
#include <type_traits>
#include <utility>
#include <vector>

#include <rgn_editor/actors/behavior/behavior.h>
#include <rgn_editor/actors/body.h>
#include <rgn_editor/actors/runtime/actor_state.h>
#include <rgn_editor/coordination/cohorts/cohort_publication.h>
#include <rgn_editor/coordination/reservations/actor_continuation.h>
#include <rgn_editor/motion_preview.h>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/scene/reservation_settings.h>

#include "../arrival/plan_preparation.h"

namespace rgn_editor {
namespace {
using namespace rgn;
using Status = MovementPreparationStatus;
// A fresh private table has one initial world generation, not a scheduling setting.
constexpr std::uint64_t initialGeneration = 1;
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
struct Source {
    std::uint64_t revision{};
    MovementState initial;
    Vec3 offset, goal;
    std::optional<NavigationArrivalSubset> subset;
    std::optional<NavigationReservationExecution> binding;
    std::shared_ptr<const Path> path;
    std::shared_ptr<const TrajectoryConstraint> terrain;
    std::shared_ptr<const GroundNavigationProvider> provider;
    std::optional<std::size_t> candidate;
    std::size_t targets{}, targetIndex{};
    float radius{}, height{}, bodyRadius{};
    BodyKind body{};
    bool enabled{}, runnable{}, arrived{}, parked{};
};
struct Staged {
    std::size_t index{};
    arrival_detail::PreparedArrivalPlan replacement;
    std::vector<NavigationTimedPoint> points;
    std::optional<NavigationReservationExecution> binding;
};
} // namespace
struct PreparedStationaryActorCohort::Implementation {
    foundation_detail::OwnedBudgetMemoryResource memory;
    std::optional<RetainedMemoryBudget::Reservation> signals;
    QueryControl control;
    std::pmr::vector<Source> sources;
    std::pmr::vector<StationaryGroundCohortMember> requests;
    std::pmr::vector<NavigationStationaryGroundBody> fixed;
    std::pmr::vector<Staged> staged;
    PreparedStationaryGroundCohort native;
    std::shared_ptr<NavigationReservations> table;
    std::shared_ptr<IReservedActorContinuation> execution;
    std::optional<NavigationIncrementalSettings> routing;
    std::optional<NavigationReservationSettings> tableSettings;
    StationaryVisibilityPolicy visibility;
    std::size_t pairChecks{};
    std::uint64_t revision{};
    double seconds{}, holdSeconds{};
    bool busy{}, published{};
    explicit Implementation(std::shared_ptr<RetainedMemoryBudget> budget)
        : memory(std::move(budget)), sources(memory.get()), requests(memory.get()),
          fixed(memory.get()), staged(memory.get()) {}

    void captureControls(const Document& document, const QueryControl& requested) {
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
    bool compatible(const QueryControl& other) const noexcept {
        return !other.observer && (!other.memoryBudget || other.memoryBudget == memory.budget());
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
    // Populate a private moving replacement; table admission and publication
    // remain separate. Failure leaves every live actor untouched.
    Status stageController(const Source& source, Staged& work, std::size_t count) const {
        const auto candidate = native.candidate(*source.candidate);
        if (arrival_detail::admitArrivalIdentifiers(
                candidate.controller()->agent(), work.replacement, memory.budget())
            != PathStatus::success)
            return Status::budgetExceeded;
        work.replacement.controller = snapshotMotionController(*candidate.controller());
        if (!work.replacement.controller)
            return Status::unsupportedPlan;
        work.replacement.preview =
            captureMotionPreview(work.replacement.controller->motionPlan(), memory.budget());
        for (std::size_t p = 0; p < count; ++p)
            work.points.push_back(*native.point(*source.candidate, p));
        return Status::success;
    }
    Status stage(StationaryActorCohortInfo& info) {
        const auto& settings = tableSettings;
        if (!settings || native.info().endSeconds <= seconds)
            return Status::invalidRequest;
        table = std::make_shared<NavigationReservations>(*settings);
        info.reservation.status = table->advance(initialGeneration, seconds);
        if (info.reservation.status != ReservationStatus::success)
            return Status::invalidRequest;
        staged.reserve(sources.size());
        std::pmr::vector<NavigationReservationRequest> publication(memory.get());
        publication.reserve(sources.size());
        std::size_t total{};
        for (std::size_t i = 0; i < sources.size(); ++i) {
            const auto& source = sources[i];
            if (!source.enabled)
                continue;
            const auto count = source.candidate ? native.pointCount(*source.candidate) : 2;
            if (total > settings->maximumPoints || count > settings->maximumPoints - total)
                return Status::budgetExceeded;
            total += count;
            auto& work = staged.emplace_back();
            work.index = i;
            work.points.reserve(count);
            if (source.candidate) {
                const auto status = stageController(source, work, count);
                if (status != Status::success)
                    return status;
            } else {
                const auto center = source.initial.position + source.offset;
                work.points = {{center, seconds}, {center, native.info().endSeconds}};
            }
            info.hostMirrorBytes += work.points.capacity() * sizeof(NavigationTimedPoint);
            work.binding = NavigationReservationExecution{}
                               .source(table)
                               .owner(initialGeneration, i + 1)
                               .body(source.bodyRadius, source.offset);
            // Moving anchors retain the requested tracking allowance; native
            // fixed members promise exact immutable observations. Match the
            // certificate and the explicit padding used by future renewals.
            const auto margin = source.candidate ? native.grant()->trackingMargin : 0.F;
            publication.push_back({i + 1, source.bodyRadius + margin, work.points});
        }
        info.reservation = table->reserveAll(initialGeneration, publication);
        if (info.reservation.status == ReservationStatus::budgetExceeded)
            return Status::budgetExceeded;
        if (info.reservation.status == ReservationStatus::stale)
            return Status::staleSource;
        if (info.reservation.status == ReservationStatus::invalidRequest)
            return Status::invalidRequest;
        return info.reservation.status == ReservationStatus::success ? Status::success
                                                                     : Status::noPath;
    }
    void captureExecution(StationaryActorCohortInfo& info) {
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
        const auto captured =
            capturePreparedReservedActorContinuation(members,
                                                     sources.size(),
                                                     table,
                                                     native.grant()->forecast.timeStep,
                                                     holdSeconds,
                                                     native.grant()->trackingMargin,
                                                     control);
        info.execution = captured.status;
        execution = captured.value;
    }
    bool current(const Document& document,
                 std::span<const ActorState> actors,
                 double now) const noexcept {
        if (document.revision != revision || actors.size() != sources.size()
            || document.actors.size() != sources.size() || now != seconds
            || document.arrivalPlacement.guidanceRouting != routing
            || document.arrivalPlacement.guidanceVisibilityPolicy != visibility
            || document.arrivalPlacement.guidancePairChecks != pairChecks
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
    void commit(std::span<ActorState> actors) noexcept {
        static_assert(std::is_nothrow_swappable_v<MovementController>);
        for (auto& work : staged) {
            auto& actor = actors[work.index];
            if (sources[work.index].candidate) {
                using std::swap;
                swap(actor.controller, *work.replacement.controller);
                swap(actor.endpointControllerStorage, work.replacement.identifiers);
                actor.preview.swap(work.replacement.preview);
                ++actor.routeRevision;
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
    try {
        result.info_.status = owner->stage(result.info_);
    } catch (const std::bad_alloc&) {
        result.info_.status = Status::budgetExceeded;
        return result;
    } catch (const std::length_error&) {
        result.info_.status = Status::budgetExceeded;
        return result;
    }
    if (result.info_.status != Status::success)
        return result;
    owner->captureExecution(result.info_);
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
        owner.commit(actors);
        info_.published = true;
        owner.busy = false;
        return {owner.table, owner.execution};
    } catch (...) {
        owner.busy = false;
        throw;
    }
}
} // namespace rgn_editor
