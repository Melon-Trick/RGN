#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/control/navigation_reservation_cbs_settings.h>
#include <rgn/motion/control/navigation_reservation_recovery.h>
#include <rgn/motion/control/reservation/forecast.h>
#include <rgn/motion/control/schedule/motion_rollout.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <memory>
#include <memory_resource>
#include <new>
#include <optional>
#include <ratio>
#include <string>
#include <utility>
#include <vector>

#include <rgn_editor/actors/body.h>
#include <rgn_editor/actors/definition.h>
#include <rgn_editor/actors/runtime/actor_state.h>
#include <rgn_editor/reporting/run_report.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/scene/reservation_settings.h>

namespace rgn_editor {
using namespace rgn;
motion_detail::MotionForecast
ActorState::reservationForecast(const ActorDefinition& definition,
                                const NavigationMotionScheduleSettings& settings,
                                std::pmr::memory_resource* memory,
                                const QueryControl& execution,
                                motion_detail::MotionForecastLimit* limit) const {
    if (limit)
        *limit = motion_detail::MotionForecastLimit::none;
    try {
        if (runnable && !arrived && !actions && !model)
            return motion_detail::buildMotionForecast(
                controller, observedMovement(), settings, memory, execution, limit);
        motion_detail::MotionForecast result(memory);
        result.metadata = reservationSchedule(definition, settings, nullptr, nullptr, execution);
        return result;
    } catch (const std::bad_alloc&) {
        if (limit)
            *limit = motion_detail::MotionForecastLimit::none;
        motion_detail::MotionForecast result(memory);
        result.metadata.status = PathStatus::budgetExceeded;
        return result;
    }
}
bool ActorState::reservationCanWait(const ActorDefinition& definition) const {
    return velocity == Vec3{} && acceleration == Vec3{} && (!actions || actions->canWait())
           && (!model || drivenForecast(definition).canHold());
}
NavigationMotionSchedule
ActorState::reservationSchedule(const ActorDefinition& definition,
                                const NavigationMotionScheduleSettings& settings,
                                std::string* diagnostic,
                                std::vector<TrajectoryConstraintStamp>* stamps,
                                const QueryControl& execution) const {
    if (stamps)
        stamps->clear();
    const auto forecast = [&]() {
        if (!runnable || arrived) {
            NavigationMotionSchedule result;
            const double end = settings.startSeconds + settings.goalHoldSeconds;
            const auto position = observedMovement().position + settings.centerOffset;
            if (!settings.valid() || !reservationCanWait(definition) || !position.finite()
                || !std::isfinite(end) || end <= settings.startSeconds)
                return result;
            result.status = PathStatus::success;
            result.terminal = observedMovement();
            result.points = {{position, settings.startSeconds}, {position, end}};
            return result;
        }
        if (actions && model)
            return actions->drivenSchedule(drivenForecast(definition), settings, stamps, execution)
                .schedule;
        if (actions)
            return actions->schedule(observedMovement(), settings, diagnostic, stamps, execution);
        if (model) {
            const auto physical = drivenForecast(definition);
            return buildDrivenSchedule(controller,
                                       *model,
                                       physical.settings,
                                       physical.observed,
                                       settings,
                                       execution)
                .schedule;
        }
        return buildMotionSchedule(controller, observedMovement(), settings, execution);
    };
    auto result = forecast();
    if (stamps && result.status == PathStatus::success && stamps->empty()) {
        const auto* plan = actions ? actions->motionPlan() : controller.motionPlan();
        const auto leaf =
            plan && plan->segmentCount() ? plan->segment(plan->segmentCount() - 1) : std::nullopt;
        const auto stamp = leaf ? leaf->constraintStamp() : std::nullopt;
        if (!stamp && runnable && !arrived) {
            result.status = PathStatus::invalidRequest;
            result.points.clear();
        } else
            stamps->assign(
                result.points.size() - 1,
                stamp.value_or(TrajectoryConstraintStamp{definition.navigationDomain, 0, 0}));
    }
    return result;
}
bool Runner::failReservation(std::size_t index, RunFailureKind code, const char* explanation) {
    auto& actor = actors_[index];
    actor.status = explanation;
    fail(index, code, explanation, actor.position);
    report_.agents[index].navigation = RunVerdict::failed;
    report_.stopped = true;
    message = explanation;
    halted_ = true;
    return false;
}
bool Runner::recoverReservations(const Document& document,
                                 std::size_t trigger,
                                 ReservationRecoveryRequest request) {
    const bool braking = request == ReservationRecoveryRequest::brake;
    if (document.reservationRouteCatalogEnabled && !braking)
        return prepareReservationCatalog(document);
    ++reservationRecoveryAttempts;
    reservationRecoverySeconds = seconds;
    const auto started = std::chrono::steady_clock::now();
    std::vector<std::size_t> indices;
    for (std::size_t i = 0; i < actors_.size(); ++i)
        if (actors_[i].reservation)
            indices.push_back(i);
    auto config = document.reservationRecovery;
    config.step(timeStep).brake(braking);
    std::vector<double> arrivals;
    bool preparedTrajectories{};
    const auto forecast = [&]() {
        preparedTrajectories = false;
        NavigationReservationRecovery failure;
        if (!config.valid() || indices.size() > config.maximumAgents)
            return failure;
        std::vector<NavigationPreparedReservation> group;
        group.reserve(indices.size());
        arrivals.clear();
        arrivals.reserve(indices.size());
        std::size_t points{};
        for (const auto index : indices) {
            const auto& actor = actors_[index];
            failure.failedAgent = group.size();
            const auto minimum = actor.runnable && !actor.arrived ? 3U : 2U;
            if (config.maximumPoints - points < minimum) {
                failure.status = PathStatus::budgetExceeded;
                return failure;
            }
            const auto preview =
                NavigationMotionScheduleSettings{}
                    .start(seconds)
                    .step(timeStep)
                    .steps(std::min(config.maximumSteps,
                                    std::max(std::size_t{1}, config.maximumPoints - points - 2)))
                    .hold(config.goalHoldSeconds)
                    .brake(config.braking)
                    .offset(actor.reservation->centerOffset);
            auto schedule = actor.reservationSchedule(document.actors[index], preview);
            if (schedule.status != PathStatus::success) {
                failure.status = schedule.status;
                return failure;
            }
            points += schedule.points.size();
            arrivals.push_back(schedule.points[schedule.points.size() - 2].seconds);
            group.push_back({*actor.reservation,
                             actor.observedMovement(),
                             std::move(schedule),
                             actor.reservationCanWait(document.actors[index])});
        }
        preparedTrajectories = true;
        return publishMotionReservations(*reservations_, std::move(group), config);
    };
    auto recovered = forecast();
    if (preparedTrajectories && recovered.status == PathStatus::noPath
        && document.reservationBrakeOnConflict
        && request == ReservationRecoveryRequest::reconcile) {
        config.brake();
        recovered = forecast();
    }
    reservationRecoveryMs =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started)
            .count();
    if (recovered.status != PathStatus::success) {
        const auto failed =
            recovered.failedAgent < indices.size() ? indices[recovered.failedAgent] : trigger;
        actors_[failed].reservationResult = recovered.conflict;
        return failReservation(failed,
                               preparedTrajectories ? RunFailureKind::reservationRecoveryFailed
                                                    : RunFailureKind::reservationPreviewFailed,
                               preparedTrajectories ? "Recalage du groupe refuse"
                                                    : "Prevision du trajet physique refusee");
    }
    for (std::size_t i = 0; i < indices.size(); ++i) {
        auto& actor = actors_[indices[i]];
        actor.controller.braking(config.braking);
        if (actor.actions)
            static_cast<void>(actor.actions->braking(config.braking));
        actor.status = config.braking ? "Freinage reserve" : "Trajet reserve";
        const auto& points = recovered.schedules[i].points;
        actor.actionReservationStart = seconds + (points[points.size() - 2].seconds - arrivals[i]);
        actor.reservedPoints = std::move(recovered.schedules[i].points);
        actor.reservationResult = recovered.conflict;
        ++actor.routeRevision;
    }
    ++reservationRecoverySuccesses;
    reservationRecoveryBraking = config.braking;
    reservationResumePending_ = config.braking && !braking && config.delayDeparture;
    return true;
}
bool Runner::maintainReservations(const Document& document) {
    if (!reservations_)
        return true;
    if (reservations_->advance(1, seconds) != ReservationStatus::success)
        return false;
    if (reservationRecoveryRequested_) {
        reservationRecoveryRequested_ = false;
        const auto first = std::ranges::find_if(
            actors_, [](const auto& actor) { return actor.reservation.has_value(); });
        if (first != actors_.end()
            && !recoverReservations(document,
                                    static_cast<std::size_t>(first - actors_.begin()),
                                    reservationBrakeRequested_
                                        ? ReservationRecoveryRequest::brake
                                        : ReservationRecoveryRequest::reconcile))
            return false;
    }
    // Reconcile the entire group before advancing any controller. A lost allocation or an
    // observed pose outside its tube cannot be repaired by moving just that body in isolation.
    if (reservationResumePending_ && std::ranges::all_of(actors_, [](const auto& actor) {
            return !actor.reservation || (actor.velocity == Vec3{} && actor.acceleration == Vec3{});
        })) {
        const auto first = std::ranges::find_if(
            actors_, [](const auto& actor) { return actor.reservation.has_value(); });
        reservationResumePending_ = false;
        if (first != actors_.end()
            && !recoverReservations(document,
                                    static_cast<std::size_t>(first - actors_.begin()),
                                    ReservationRecoveryRequest::resume))
            return false;
    }
    for (std::size_t i = 0; i < actors_.size(); ++i) {
        const auto& actor = actors_[i];
        if (!actor.reservation)
            continue;
        const auto sample = reservations_->sample(1, i + 1, seconds);
        const float margin = sample.radius - actor.reservation->radius;
        if (sample.status != ReservationStatus::success || margin < 0
            || (sample.position - actor.position - actor.reservation->centerOffset).length()
                   > margin) {
            if (!document.reservationAutomaticRecovery)
                return failReservation(
                    i, RunFailureKind::reservationRecoveryDisabled, "Recalage desactive");
            if (!recoverReservations(document,
                                     i,
                                     actor.controller.isBraking()
                                             || document.reservationRecovery.braking
                                         ? ReservationRecoveryRequest::brake
                                         : ReservationRecoveryRequest::reconcile))
                return false;
            break;
        }
    }
    for (std::size_t i = 0; i < actors_.size(); ++i) {
        auto& actor = actors_[i];
        if (!actor.reservation
            || (!actor.arrived && actor.runnable
                && !(actor.controller.isBraking() && actor.velocity == Vec3{}
                     && actor.acceleration == Vec3{})))
            continue;
        const double end = seconds + document.reservationRecovery.goalHoldSeconds;
        const auto position = actor.position + actor.reservation->centerOffset;
        const std::array hold{NavigationTimedPoint{position, seconds},
                              NavigationTimedPoint{position, end}};
        actor.reservationResult = reservations_->reserve(
            1,
            i + 1,
            actor.reservation->radius + document.reservationRecovery.trackingMargin,
            hold);
        if (actor.reservationResult.status != ReservationStatus::success)
            return failReservation(
                i, RunFailureKind::reservationOccupiedGoal, "Destination encore occupee");
        actor.reservedPoints.assign(hold.begin(), hold.end());
    }
    return true;
}
bool Runner::reserveLeg(std::size_t index, const Document& document) {
    auto& actor = actors_[index];
    if (!reservations_ || !actor.reservation || !actor.runnable || actor.arrived)
        return true;
    if (actor.velocity != Vec3{} || actor.acceleration != Vec3{}
        || (actor.model && !actor.drivenForecast(document.actors[index]).canHold()))
        return failReservation(index,
                               RunFailureKind::reservationExecutorUnsupported,
                               "Reservation : executant dynamique requis");
    auto config = NavigationMotionScheduleSettings{}
                      .steps(document.reservationRecovery.maximumSteps)
                      .hold(document.reservationRecovery.goalHoldSeconds)
                      .start(seconds)
                      .step(timeStep)
                      .offset(actor.reservation->centerOffset);
    std::string previewFailure;
    const auto preview = actor.reservationSchedule(document.actors[index], config, &previewFailure);
    if (preview.status != PathStatus::success)
        return failReservation(index,
                               RunFailureKind::reservationPreviewFailed,
                               previewFailure.empty() ? "Horaire physique non disponible"
                                                      : previewFailure.c_str());
    const auto schedule = reservations_->schedule(1,
                                                  index + 1,
                                                  actor.reservation->radius
                                                      + document.reservationRecovery.trackingMargin,
                                                  preview.points);
    actor.reservationResult = schedule.conflict;
    if (schedule.conflict.status != ReservationStatus::success)
        return failReservation(
            index, RunFailureKind::reservationScheduleFailed, "Aucun creneau reserve");
    actor.reservedPoints = schedule.points;
    actor.actionReservationStart = seconds + schedule.delaySeconds;
    ++actor.routeRevision;
    actor.status = schedule.delaySeconds > 0 ? "Depart differe" : "Trajet reserve";
    return true;
}
bool Runner::prepareReservations(const Document& document, bool continuation) {
    reservations_.reset();
    reservationRecoveryRequested_ = false;
    reservationResumePending_ = false;
    reservationBrakeRequested_ = reservationRecoveryBraking = false;
    reservationRecoveryAttempts = reservationRecoverySuccesses = 0;
    reservationRecoveryMs = reservationRecoverySeconds = 0;
    if (!document.reservationsEnabled)
        return true;
    if (!document.reservationRecovery.valid())
        return false;
    const auto settings = reservationSettings(document);
    if (!settings)
        return false;
    reservations_ = std::make_shared<NavigationReservations>(*settings);
    if (reservations_->advance(1, seconds) != ReservationStatus::success)
        return false;
    const double horizon = seconds
                           + static_cast<double>(document.reservationRecovery.maximumSteps)
                                 * static_cast<double>(timeStep)
                           + document.reservationRecovery.goalHoldSeconds;
    if (!std::isfinite(horizon) || horizon <= seconds)
        return false;
    // Occupy every enabled starting body before replacing waits with planned motion. A later
    // planning failure cannot let an earlier route pass through an unregistered stationary body.
    for (std::size_t i = 0; i < actors_.size(); ++i) {
        auto& actor = actors_[i];
        const auto& definition = document.actors[i];
        if (!definition.enabled)
            continue;
        const float radius = bodyEnclosingRadius(definition.body,
                                                 definition.profile.radius,
                                                 definition.profile.height,
                                                 actor.controller.agent().radius);
        const Vec3 offset{0, 0, definition.profile.height * .5F};
        actor.reservation = NavigationReservationExecution{}
                                .source(reservations_)
                                .owner(1, i + 1)
                                .body(radius, offset);
        const std::array wait{NavigationTimedPoint{actor.position + offset, seconds},
                              NavigationTimedPoint{actor.position + offset, horizon}};
        const auto result = reservations_->reserve(
            1, i + 1, radius + document.reservationRecovery.trackingMargin, wait);
        actor.reservationResult = result;
        if (result.status != ReservationStatus::success)
            return failReservation(
                i, RunFailureKind::reservationInitialOverlap, "Corps initiaux non reservables");
        actor.reservedPoints.assign(wait.begin(), wait.end());
    }
    if (document.formation.enabled && document.formation.moving)
        return prepareMovingFormation(document);
    if (document.reservationRouteCatalogEnabled)
        return prepareReservationCatalog(document);
    if (continuation
        || document.reservationRecovery.algorithm == NavigationReservationAlgorithm::cbs
        || (document.reservationRecovery.delayDeparture
            && document.reservationRecovery.maximumPriorityOrders > 1)) {
        const auto first = std::ranges::find_if(
            actors_, [](const auto& actor) { return actor.reservation.has_value(); });
        return first == actors_.end()
               || recoverReservations(document, static_cast<std::size_t>(first - actors_.begin()));
    }
    for (std::size_t i = 0; i < actors_.size(); ++i)
        if (!reserveLeg(i, document))
            return false;
    return true;
}
} // namespace rgn_editor
