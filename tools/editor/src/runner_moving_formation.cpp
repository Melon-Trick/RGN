#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/motion/control/navigation_moving_formation.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/motion_plan_support.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <utility>
#include <vector>

#include <rgn_editor/body_audit.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/timing.h>

#include "rgn/navigation/foundation/navigation_domain.h"
#include "rgn/navigation/foundation/navigation_types.h"
#include "rgn/planning/coordination/navigation_reservations.h"
#include "rgn/planning/core/navigation_pathing_types.h"
#include "rgn/planning/core/query_options.h"
#include "rgn_editor/actors/behavior/behavior.h"
#include "rgn_editor/reporting/run_report.h"
#include "rgn_editor/scene/document.h"

namespace rgn_editor {
using namespace rgn;
bool Runner::prepareMovingFormation(const Document& document) {
    const auto start = std::chrono::steady_clock::now();
    movingFormationResult = NavigationMovingFormationResult{};
    movingFormationPoint_ = 0;
    movingFormationMembers_.clear();
    movingFormationMembers_.shrink_to_fit();
    movingFormationStorage_.reset();
    formationAgents.clear();
    const auto refused = [&](PathStatus status, const char* reason) {
        movingFormationResult.status = status;
        formationResult.status = status;
        message = reason;
        formationMs = elapsedMilliseconds(start);
        halted_ = true;
        report_.stopped = true;
        report_.error = reason;
        return false;
    };
    const auto& program = document.formation;
    if (!reservations_ || program.guide.empty() || document.groupTraffic.enabled)
        return refused(PathStatus::invalidRequest,
                       "Formation mobile : guide et reservations de groupe requis");
    if (routingBudget_) {
        movingFormationStorage_ = routingBudget_->tryReserve(0);
        if (!movingFormationStorage_)
            return refused(PathStatus::budgetExceeded,
                           "Formation mobile : admission memoire refusee");
    }
    const auto admit = [&](std::size_t count, std::size_t bytes) {
        if (!movingFormationStorage_)
            return true;
        const auto used = movingFormationStorage_->bytes();
        if (count > (std::numeric_limits<std::size_t>::max() - used) / bytes)
            return false;
        return movingFormationStorage_->resize(used + count * bytes);
    };
    if (!admit(actors_.size(), sizeof(NavigationMovingFormationAgent) + sizeof(std::uint64_t)))
        return refused(PathStatus::budgetExceeded, "Formation mobile : admission membres refusee");
    movingFormationMembers_.reserve(actors_.size());
    formationAgents.reserve(actors_.size());
    for (std::size_t i = 0; i < actors_.size(); ++i) {
        auto& actor = actors_[i];
        const auto& definition = document.actors[i];
        if (!definition.enabled || definition.behavior.kind == BehaviorKind::idle)
            continue;
        if (definition.behavior.kind != BehaviorKind::once || actor.model || actor.actions
            || !actor.runnable || !actor.reservation)
            return refused(PathStatus::invalidRequest,
                           "Formation mobile : mouvement cinematique continu requis");
        const auto* source = actor.controller.motionPlan();
        if (!source || source->segmentCount() != 1 || source->departure(0))
            return refused(PathStatus::invalidRequest, "Formation mobile : support continu requis");
        const auto& profile = actor.controller.agent();
        if (!admit(profile.domains.values().size() + profile.actions.values().size(),
                   2 * sizeof(NavDomain)))
            return refused(PathStatus::budgetExceeded,
                           "Formation mobile : admission profils refusee");
        // O(D) lookup/O(1) local space per member, instead of an O(1) allocated
        // facade wrapping the full plan. Remove that allocation and P+C pinned
        // source/curve bytes; shared terrain, profile copies and group buffers stay.
        // Allocator/destruction and physical forecast costs are separate.
        auto constraint = motion_detail::MotionPlanSupportAccess::retain(*source);
        const auto clearance = source->clearanceRadius();
        if (!constraint)
            return refused(PathStatus::invalidRequest, "Formation mobile : oracle absent");
        movingFormationMembers_.push_back(
            {i + 1,
             actor.controller.agent(),
             actor.observedMovement(),
             std::move(constraint),
             clearance,
             actor.reservation->radius + document.reservationRecovery.trackingMargin,
             actor.reservation->centerOffset});
        formationAgents.push_back(i + 1);
    }
    auto config = program.motion;
    config.layout(program.settings)
        .timing(NavigationMotionScheduleSettings{}
                    .start(seconds)
                    .step(timeStep)
                    .steps(document.reservationRecovery.maximumSteps)
                    .hold(document.reservationRecovery.goalHoldSeconds));
    QueryControl control;
    control.memoryBudget = routingBudget_;
    auto built = buildMovingFormation(movingFormationMembers_, program.guide, config, control);
    if (built.status != PathStatus::success) {
        movingFormationResult = std::move(built);
        return refused(movingFormationResult.status,
                       "Formation mobile : trajectoire commune refusee");
    }
    std::vector<std::vector<NavigationTimedPoint>> saved;
    if (!admit(built.tracks.size(), sizeof(std::vector<NavigationTimedPoint>)))
        return refused(PathStatus::budgetExceeded, "Formation mobile : admission traces refusee");
    saved.reserve(built.tracks.size());
    for (const auto& track : built.tracks) {
        if (!admit(track.points.size(), sizeof(NavigationTimedPoint)))
            return refused(PathStatus::budgetExceeded,
                           "Formation mobile : admission traces refusee");
        auto& points = saved.emplace_back();
        points.reserve(track.points.size());
        for (const auto& point : track.points)
            points.push_back({point.position + track.reservationOffset, point.seconds});
    }
    const auto admitted = reserveMovingFormation(*reservations_, 1, built, control);
    if (admitted.status != ReservationStatus::success)
        return refused(PathStatus::noPath, "Formation mobile : reservation commune refusee");
    built.admission = admitted;
    for (std::size_t member = 0; member < formationAgents.size(); ++member) {
        auto& actor = actors_[static_cast<std::size_t>(formationAgents[member] - 1)];
        actor.reservedPoints = std::move(saved[member]);
        actor.status = "Formation mobile";
        actor.arrived = actor.parked = false;
        if (!actor.targets.empty())
            actor.targets.back() = built.tracks[member].points.back().position;
    }
    movingFormationResult = std::move(built);
    formationResult.status = PathStatus::success;
    formationForecastSteps = movingFormationResult.steps;
    formationMs = elapsedMilliseconds(start);
    return true;
}
bool Runner::stepMovingFormation(const Document& document) {
    const auto start = std::chrono::steady_clock::now();
    if (reservationRecoveryRequested_) {
        reservationRecoveryRequested_ = false;
        message = "Formation mobile : reprise collective depuis un etat mobile non supportee";
        halted_ = true;
        return false;
    }
    if (!reservations_ || movingFormationResult.status != PathStatus::success
        || reservations_->advance(1, seconds) != ReservationStatus::success)
        return false;
    for (std::size_t member = 0; member < formationAgents.size(); ++member)
        movingFormationMembers_[member].observed =
            actors_[static_cast<std::size_t>(formationAgents[member] - 1)].observedMovement();
    QueryControl control;
    control.memoryBudget = routingBudget_;
    const auto proposal = rgn::stepMovingFormation(movingFormationResult,
                                                   movingFormationMembers_,
                                                   movingFormationPoint_,
                                                   reservations_.get(),
                                                   1,
                                                   control);
    if (proposal.status != PathStatus::success) {
        movingFormationResult.failure = proposal.failure;
        halted_ = true;
        ++blockedSteps;
        message = "Formation mobile : pas collectif refuse";
        return false;
    }
    if (proposal.next.empty())
        return true;
    for (std::size_t member = 0; member < formationAgents.size(); ++member) {
        const auto index = static_cast<std::size_t>(formationAgents[member] - 1);
        const auto from = actors_[index].position, to = proposal.next[member].position;
        auto hit = bodyAudit_->terrain(document.actors[index], from, to);
        for (std::size_t other = 0; !hit && other < actors_.size(); ++other) {
            if (other == index || !document.actors[other].enabled)
                continue;
            auto next = actors_[other].position;
            for (std::size_t candidate = 0; candidate < formationAgents.size(); ++candidate)
                if (formationAgents[candidate] == other + 1)
                    next = proposal.next[candidate].position;
            hit = BodyAudit::actors(document.actors[index],
                                    from,
                                    to,
                                    document.actors[other],
                                    actors_[other].position,
                                    next);
        }
        if (hit) {
            fail(index,
                 RunFailureKind::formationCollision,
                 "Pas collectif bloque",
                 hit->position,
                 hit->penetration);
            report_.agents[index].bodyFailed = true;
            report_.agents[index].navigation = RunVerdict::failed;
            halted_ = true;
            return false;
        }
    }
    for (std::size_t a = 0; a < formationAgents.size(); ++a)
        for (std::size_t b = a + 1; b < formationAgents.size(); ++b)
            minimumSeparation = std::min(
                minimumSeparation,
                distance(proposal.next[a].position + movingFormationMembers_[a].reservationOffset,
                         proposal.next[b].position + movingFormationMembers_[b].reservationOffset)
                    - movingFormationMembers_[a].reservationRadius
                    - movingFormationMembers_[b].reservationRadius);
    // No actor is published until the entire native and host proposal is accepted.
    for (std::size_t member = 0; member < formationAgents.size(); ++member) {
        const auto index = static_cast<std::size_t>(formationAgents[member] - 1);
        auto& actor = actors_[index];
        const auto& next = proposal.next[member];
        actor.position = next.position;
        actor.velocity = next.velocity;
        actor.acceleration = next.acceleration;
        actor.movement = proposal.commands[member];
        actor.preferred = next.velocity;
        actor.physicalSupport = next.support;
        actor.dynamics.motion.state.transform.forward = next.forward;
        actor.dynamics.motion.state.transform.up = next.up;
        actor.arrived = actor.parked = proposal.completed;
        actor.status = proposal.completed ? "Arrive en formation" : "Formation mobile";
        if (proposal.completed)
            actor.completedLegs = 1;
        static_cast<void>(avoidanceRuntime_->solver().setPosition(
            actor.avoidanceId, actor.position + actor.avoidanceOffset));
        if (actor.trail.size() < document.maximumTrailPoints)
            actor.trail.push_back(actor.position);
    }
    movingFormationPoint_ = proposal.nextPoint;
    seconds = proposal.seconds;
    auditFrame(document, false);
    timeline_.record(actors_, report_.steps, seconds);
    stepMs = elapsedMilliseconds(start);
    return true;
}
} // namespace rgn_editor
