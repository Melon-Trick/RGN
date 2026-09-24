#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/navigation_motion_schedule.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <memory>

#include <bts_editor/actor_body.h>
#include <bts_editor/document.h>
#include <bts_editor/run_report.h>
#include <bts_editor/runner.h>

namespace bts_editor {
using namespace beyond_the_stars;
bool Runner::failReservation(std::size_t index, const char* code, const char* explanation) {
    auto& actor = actors_[index];
    actor.status = explanation;
    fail(index, code, explanation, actor.position);
    report_.agents[index].navigation = RunVerdict::failed;
    report_.stopped = true;
    message = explanation;
    halted_ = true;
    return false;
}
bool Runner::maintainReservations(const Document& document) {
    if (!reservations_)
        return true;
    if (reservations_->advance(1, seconds) != ReservationStatus::success)
        return false;
    for (std::size_t i = 0; i < actors_.size(); ++i) {
        auto& actor = actors_[i];
        if (!actor.reservation || (!actor.arrived && actor.runnable))
            continue;
        const double end = seconds + document.reservationPreview.goalHoldSeconds;
        const auto position = actor.position + actor.reservation->centerOffset;
        const std::array hold{NavigationTimedPoint{position, seconds},
                              NavigationTimedPoint{position, end}};
        actor.reservationResult = reservations_->reserve(
            1, i + 1, actor.reservation->radius + document.reservationTrackingMargin, hold);
        if (actor.reservationResult.status != ReservationStatus::success)
            return failReservation(i, "reservation_occupied_goal", "Destination encore occupee");
        actor.reservedPoints.assign(hold.begin(), hold.end());
    }
    return true;
}
bool Runner::reserveLeg(std::size_t index, const Document& document) {
    auto& actor = actors_[index];
    if (!reservations_ || !actor.reservation || !actor.runnable || actor.arrived)
        return true;
    if (actor.actions || actor.model || actor.velocity != Vec3{} || actor.acceleration != Vec3{})
        return failReservation(
            index, "reservation_executor_unsupported", "Reservation : executant dynamique requis");
    auto config = document.reservationPreview;
    config.start(seconds).step(timeStep).offset(actor.reservation->centerOffset);
    const auto preview = buildMotionSchedule(actor.controller, actor.observedMovement(), config);
    if (preview.status != PathStatus::success)
        return failReservation(
            index, "reservation_preview_failed", "Horaire physique non disponible");
    const auto schedule =
        reservations_->schedule(1,
                                index + 1,
                                actor.reservation->radius + document.reservationTrackingMargin,
                                preview.points);
    actor.reservationResult = schedule.conflict;
    if (schedule.conflict.status != ReservationStatus::success)
        return failReservation(index, "reservation_schedule_failed", "Aucun creneau reserve");
    actor.reservedPoints = schedule.points;
    ++actor.routeRevision;
    actor.status = schedule.delaySeconds > 0 ? "Depart differe" : "Trajet reserve";
    return true;
}
bool Runner::prepareReservations(const Document& document) {
    reservations_.reset();
    if (!document.reservationsEnabled)
        return true;
    if (!document.reservationPreview.valid() || !std::isfinite(document.reservationTrackingMargin)
        || document.reservationTrackingMargin < 0)
        return false;
    auto settings = NavigationReservationSettings{}
                        .delayStep(static_cast<double>(timeStep))
                        .delaySteps(document.reservationDelaySteps);
    reservations_ = std::make_shared<NavigationReservations>(settings);
    if (reservations_->advance(1, seconds) != ReservationStatus::success)
        return false;
    const double horizon = seconds
                           + static_cast<double>(document.reservationPreview.maximumSteps)
                                 * static_cast<double>(timeStep)
                           + document.reservationPreview.goalHoldSeconds;
    if (!std::isfinite(horizon) || horizon <= seconds)
        return false;
    // Occupy every enabled starting body before replacing waits with planned motion. A later
    // planning failure cannot let an earlier route pass through an unregistered stationary body.
    for (std::size_t i = 0; i < actors_.size(); ++i) {
        auto& actor = actors_[i];
        const auto& definition = document.actors[i];
        if (!definition.enabled)
            continue;
        const float radius =
            std::max(actor.controller.agent().radius,
                     actorCollisionShape(
                         definition.body, definition.profile.radius, definition.profile.height)
                         .boundingRadius());
        const Vec3 offset{0, 0, definition.profile.height * .5F};
        actor.reservation = NavigationReservationExecution{}
                                .source(reservations_)
                                .owner(1, i + 1)
                                .body(radius, offset);
        const std::array wait{NavigationTimedPoint{actor.position + offset, seconds},
                              NavigationTimedPoint{actor.position + offset, horizon}};
        const auto result =
            reservations_->reserve(1, i + 1, radius + document.reservationTrackingMargin, wait);
        actor.reservationResult = result;
        if (result.status != ReservationStatus::success)
            return failReservation(
                i, "reservation_initial_overlap", "Corps initiaux non reservables");
        actor.reservedPoints.assign(wait.begin(), wait.end());
    }
    for (std::size_t i = 0; i < actors_.size(); ++i)
        if (!reserveLeg(i, document))
            return false;
    return true;
}
} // namespace bts_editor
