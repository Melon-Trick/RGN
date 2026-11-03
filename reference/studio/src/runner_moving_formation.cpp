#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/motion/avoidance/physical_avoidance.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_moving_formation.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/motion_plan_support.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <type_traits>
#include <utility>
#include <vector>

#include <rgn_editor/actors/runtime/actor_state.h>
#include <rgn_editor/body_audit.h>
#include <rgn_editor/reporting/run_failure_code.h>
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
namespace {
struct FormationPreparationRefusal {
    PathStatus status;
    const char* reason;
};
// Private candidate phases, never actor/world publication. Borrow the stable
// document/observations and the existing build-owned vectors for this synchronous
// call. Admission is the owning lease's bool(count, elementBytes) contract: same
// order, arguments and refusal causes; no reset, hidden quota or work refund.
// Helpers add O(1) stack state and no allocator/callback wrapper. Profile/support
// capture, vector growth, native queries and retirement retain their prior costs.
template <class Admission>
std::optional<FormationPreparationRefusal>
captureFormationMembers(const Document& document,
                        std::span<const ActorState> actors,
                        std::vector<NavigationMovingFormationAgent>& members,
                        std::vector<std::uint64_t>& identities,
                        Admission& admit) {
    for (std::size_t i = 0; i < actors.size(); ++i) {
        auto& actor = actors[i];
        const auto& definition = document.actors[i];
        if (!definition.enabled || definition.behavior.kind == BehaviorKind::idle)
            continue;
        if (definition.behavior.kind != BehaviorKind::once || actor.model || actor.actions
            || !actor.runnable || !actor.reservation)
            return FormationPreparationRefusal{
                PathStatus::invalidRequest,
                "Formation mobile : mouvement cinematique continu requis"};
        const auto* source = actor.controller.motionPlan();
        if (!source || source->segmentCount() != 1 || source->departure(0))
            return FormationPreparationRefusal{PathStatus::invalidRequest,
                                               "Formation mobile : support continu requis"};
        const auto& profile = actor.controller.agent();
        if (!admit(profile.domains.values().size() + profile.actions.values().size(),
                   2 * sizeof(NavDomain)))
            return FormationPreparationRefusal{PathStatus::budgetExceeded,
                                               "Formation mobile : admission profils refusee"};
        // O(D) lookup/O(1) local space per member, instead of an O(1) allocated
        // facade wrapping the full plan. Remove that allocation and P+C pinned
        // source/curve bytes; shared terrain, profile copies and group buffers stay.
        // Allocator/destruction and physical forecast costs are separate.
        auto constraint = motion_detail::MotionPlanSupportAccess::retain(*source);
        const auto clearance = source->clearanceRadius();
        if (!constraint)
            return FormationPreparationRefusal{PathStatus::invalidRequest,
                                               "Formation mobile : oracle absent"};
        members.push_back({i + 1,
                           actor.controller.agent(),
                           actor.observedMovement(),
                           std::move(constraint),
                           clearance,
                           actor.reservation->radius + document.reservationRecovery.trackingMargin,
                           actor.reservation->centerOffset});
        identities.push_back(i + 1);
    }
    return std::nullopt;
}
template <class Admission>
std::optional<FormationPreparationRefusal>
saveFormationTracks(const NavigationMovingFormationResult& built,
                    std::vector<std::vector<NavigationTimedPoint>>& saved,
                    Admission& admit) {
    if (!admit(built.tracks.size(), sizeof(std::vector<NavigationTimedPoint>)))
        return FormationPreparationRefusal{PathStatus::budgetExceeded,
                                           "Formation mobile : admission traces refusee"};
    saved.reserve(built.tracks.size());
    for (const auto& track : built.tracks) {
        if (!admit(track.points.size(), sizeof(NavigationTimedPoint)))
            return FormationPreparationRefusal{PathStatus::budgetExceeded,
                                               "Formation mobile : admission traces refusee"};
        auto& points = saved.emplace_back();
        points.reserve(track.points.size());
        for (const auto& point : track.points)
            points.push_back({point.position + track.reservationOffset, point.seconds});
    }
    return std::nullopt;
}
// Read-only host certification of the same complete native proposal. Actor/member
// views stay borrowed and stable through the synchronous frame. Preserve terrain,
// neighbour and member visitation order; no publication or new collision policy.
// K members/N actors: O(K) lookup and O(N*K) host work per member, O(1)
// auxiliary storage, excluding swept-query allocation/callback/reclamation costs.
// The complete K-member audit keeps O(K*K*N) host work; this extraction neither
// changes asymptotics nor claims a CPU gain or an additional geometry certificate.
Vec3 formationPosition(std::span<const ActorState> actors,
                       std::span<const std::uint64_t> members,
                       const NavigationMovingFormationStep& proposal,
                       std::size_t actor) {
    auto next = actors[actor].position;
    for (std::size_t candidate = 0; candidate < members.size(); ++candidate)
        if (members[candidate] == actor + 1)
            next = proposal.next[candidate].position;
    return next;
}
std::optional<BodyContact> formationContact(const Document& document,
                                            const BodyAudit& audit,
                                            std::span<const ActorState> actors,
                                            std::span<const std::uint64_t> members,
                                            const NavigationMovingFormationStep& proposal,
                                            std::size_t member) {
    const auto index = static_cast<std::size_t>(members[member] - 1);
    const auto from = actors[index].position, to = proposal.next[member].position;
    auto hit = audit.terrain(document.actors[index], from, to);
    for (std::size_t other = 0; !hit && other < actors.size(); ++other) {
        if (other == index || !document.actors[other].enabled)
            continue;
        hit = BodyAudit::actors(document.actors[index],
                                from,
                                to,
                                document.actors[other],
                                actors[other].position,
                                formationPosition(actors, members, proposal, other));
    }
    return hit;
}
} // namespace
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
    if (const auto failure = captureFormationMembers(
            document, actors_, movingFormationMembers_, formationAgents, admit))
        return refused(failure->status, failure->reason);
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
    if (const auto failure = saveFormationTracks(built, saved, admit))
        return refused(failure->status, failure->reason);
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
        const auto hit =
            formationContact(document, *bodyAudit_, actors_, formationAgents, proposal, member);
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
    const auto* physical = queryPhysicalAvoidance(avoidanceRuntime_->solver());
    if (!physical) {
        halted_ = true;
        message = "Capacite d'evitement physique indisponible";
        return false;
    }
    // Prepare all potentially allocating terminal strings before publishing any
    // motion. Reuse the ordinary terminal owner and authored-motion contract;
    // these proposals never advance a second controller or apply host physics.
    framePublication_.capture(actors_);
    auto terminal = framePublication_.prepared();
    for (const auto identity : formationAgents) {
        const auto index = static_cast<std::size_t>(identity - 1);
        auto& next = terminal[index];
        next.arrived = next.parked = proposal.completed;
        next.status = proposal.completed ? "Arrive en formation" : "Formation mobile";
        if (proposal.completed)
            next.completedLegs = 1;
    }
    for (std::size_t member = 0; member < formationAgents.size(); ++member)
        actors_[static_cast<std::size_t>(formationAgents[member] - 1)].proposedMotion =
            proposal.next[member];
    // The shared transaction admits every trace, checks every synchronization
    // result and publishes all observations together. A solver refusal requires
    // reset, without claiming rollback of partially synchronized foreign state.
    if (!commitActorFrame(document, *physical))
        return false;
    static_assert(std::is_nothrow_copy_assignable_v<MovementCommand>);
    framePublication_.publish(actors_);
    for (std::size_t member = 0; member < formationAgents.size(); ++member) {
        auto& actor = actors_[static_cast<std::size_t>(formationAgents[member] - 1)];
        actor.movement = proposal.commands[member];
        actor.preferred = proposal.next[member].velocity;
    }
    for (std::size_t a = 0; a < formationAgents.size(); ++a)
        for (std::size_t b = a + 1; b < formationAgents.size(); ++b)
            minimumSeparation = std::min(
                minimumSeparation,
                distance(proposal.next[a].position + movingFormationMembers_[a].reservationOffset,
                         proposal.next[b].position + movingFormationMembers_[b].reservationOffset)
                    - movingFormationMembers_[a].reservationRadius
                    - movingFormationMembers_[b].reservationRadius);
    movingFormationPoint_ = proposal.nextPoint;
    seconds = proposal.seconds;
    auditFrame(document, false);
    timeline_.record(actors_, report_.steps, seconds);
    stepMs = elapsedMilliseconds(start);
    return true;
}
} // namespace rgn_editor
