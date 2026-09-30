#include <beyond_the_stars/engine/session/navigation_service.h>
#include <beyond_the_stars/motion/actions/navigation_action_system.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_domain_route.h>
#include <beyond_the_stars/planning/core/navigation_domain_transition.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

#include <bts_editor/action_session.h>
#include <bts_editor/actors/body.h>

#include "bts_editor/action_trajectory.h"
#include "bts_editor/body_audit.h"
#include "bts_editor/scene/document.h"
#include "bts_editor/geometry/scene_object.h"

namespace bts_editor {
using namespace beyond_the_stars;
namespace {
std::optional<Vec3> endpoint(const GroundNavigationProvider& provider,
                             Vec3 requested,
                             const QueryOptions& query,
                             float tolerance) {
    const auto estimate = provider.estimatePath(requested, requested, query);
    if (!estimate || (estimate.endpoint - requested).length() > tolerance)
        return {};
    return estimate.endpoint;
}
} // namespace
ActionSession::ActionSession(const std::shared_ptr<const GroundNavigationProvider>& provider,
                             const Document& document,
                             const ActorDefinition& actor,
                             const BodyAudit& collision)
    : actor_(actor), limits_(actor.capabilities), collision_(collision) {
    const auto settings = limits_.groundSettings(document.ground);
    if (!limits_.customLimits) {
        limits_.jumpRise = settings.maximumJumpRise;
        limits_.jumpDistance = settings.maximumJumpDistance;
        limits_.fallDistance = settings.maximumFallDistance;
    }
    const auto id = service_.registerProvider(provider);
    auto profile = actor.profile;
    profile.radius = bodyClearanceRadius(actor.body, profile.radius, profile.height, true);
    profile.actions = {};
    const auto registration = NavigationActionRegistration::external(1, 600);
    if (limits_.jump || limits_.drop) {
        static_cast<void>(profile.actions.allow(navigation_actions::groundLink));
        if (!service_.registerProviderLinkHandler(navigation_domains::ground, registration))
            throw std::runtime_error("Enregistrement saut/chute refuse");
    }
    for (const auto action : {climbAction, ladderAction}) {
        if (action == climbAction ? !limits_.climb : !limits_.ladder)
            continue;
        static_cast<void>(profile.actions.allow(action));
        if (!service_.registerActionHandler(action, registration))
            throw std::runtime_error("Enregistrement escalade/echelle refuse");
    }
    auto controller = actor.controller;
    controller.waypointTolerance = std::min(controller.waypointTolerance, .025F);
    const auto handle = service_.registerAgent(profile, controller);
    if (!id || !handle)
        throw std::runtime_error("Session d'actions invalide");
    agent_ = *handle;
    for (const auto& object : document.objects()) {
        if (!object.enabled || object.traversal == ObjectTraversal::none)
            continue;
        const bool ladder = object.traversal == ObjectTraversal::ladder;
        if (ladder ? !limits_.ladder : !limits_.climb)
            continue;
        const float tolerance =
            std::max(document.ground.cellSize * 2, document.ground.cellHeight * 2);
        const auto entry = endpoint(*provider,
                                    transformPoint(object.transform, object.traversalEntry),
                                    actor.query,
                                    tolerance);
        const auto exit = endpoint(*provider,
                                   transformPoint(object.transform, object.traversalExit),
                                   actor.query,
                                   tolerance);
        if (!entry || !exit) {
            linkDiagnostic_ = "Acces hors navmesh : " + object.name;
            continue;
        }
        if (!ladder && std::abs(exit->z - entry->z) > limits_.climbHeight) {
            linkDiagnostic_ = "Hauteur d'escalade depassee : " + object.name;
            continue;
        }
        // Authored access points define the face to climb. Raise feet above the
        // upper edge before crossing it; Jolt rejects blocked or floating access.
        const float top = std::max(entry->z, exit->z) + .1F;
        std::vector<Vec3> guide{*entry, {entry->x, entry->y, top}, {exit->x, exit->y, top}, *exit};
        NavDomainTransition transition;
        transition.fromProvider = *id;
        transition.toProvider = *id;
        transition.entry = *entry;
        transition.exit = *exit;
        transition.action = ladder ? ladderAction : climbAction;
        transition.constraint.motion = NavigationTransitionMotion::guided;
        transition.constraint.maximumSpeed = ladder ? limits_.ladderSpeed : limits_.climbSpeed;
        transition.constraint.guidePoints = guide;
        float length = 0;
        for (std::size_t i = 1; i < guide.size(); ++i)
            length += (guide[i] - guide[i - 1]).length();
        transition.constraint.duration = length / transition.constraint.maximumSpeed;
        transition.traversalCost = length;
        // Validate each direction independently: source triangle normals and body
        // contacts must not silently grant the opposite traversal.
        for (int direction = 0; direction < 2; ++direction) {
            TransitionTraversal selected;
            selected.action = transition.action;
            selected.constraint = transition.constraint;
            std::string failure;
            if (ActionTrajectory::build(selected,
                                        transition.entry,
                                        transition.exit,
                                        limits_,
                                        actor_,
                                        collision_,
                                        failure)) {
                if (!service_.addTransition(transition))
                    linkDiagnostic_ = "Lien invalide : " + object.name;
            } else
                linkDiagnostic_ = failure + " : " + object.name;
            std::swap(transition.entry, transition.exit);
            std::reverse(transition.constraint.guidePoints.begin(),
                         transition.constraint.guidePoints.end());
        }
    }
}
bool ActionSession::plan(Vec3 start, Vec3 goal, const QueryOptions& options) {
    failure_.clear();
    message_.clear();
    trajectory_.reset();
    drivenTrajectories_.reset();
    pending_.reset();
    guides_.clear();
    NavigationServiceRequestSettings settings;
    settings.pathfinding = options;
    if (!service_.navigate(agent_, start, goal, settings)) {
        failure_ = "route_unavailable";
        return false;
    }
    const auto route = service_.route(agent_);
    const auto status = service_.status(agent_);
    if (route)
        route_ = route->query;
    if (!route || status.state == NavigationServiceState::failed
        || route_.status != PathStatus::success) {
        failure_ = "route_unavailable";
        message_ = linkDiagnostic_.empty() ? status.message : linkDiagnostic_;
        return false;
    }
    if (!limits_.allows(route_.path)) {
        failure_ = "capability_denied";
        return false;
    }
    plan_ = service_.motionPlan(agent_);
    if (!plan_) {
        failure_ = "action_plan_invalid";
        return false;
    }
    auto physical = std::make_shared<std::vector<std::shared_ptr<const ActionTrajectory>>>(
        plan_->segmentCount());
    std::size_t samples = 0;
    for (std::size_t i = 0; i < plan_->segmentCount(); ++i) {
        const auto* action = plan_->departure(i);
        if (!action)
            continue;
        const auto first = plan_->segmentRange(i), last = plan_->segmentRange(i + 1);
        if (!first || !last) {
            failure_ = "action_plan_invalid";
            return false;
        }
        auto trajectory =
            ActionTrajectory::build(*action,
                                    plan_->path().points[first->lastPathPoint].position,
                                    plan_->path().points[last->firstPathPoint].position,
                                    limits_,
                                    actor_,
                                    collision_,
                                    failure_);
        if (!trajectory)
            return false;
        samples += trajectory->samples().size();
        if (samples > 64000) {
            failure_ = "action_budget";
            return false;
        }
        guides_.push_back(trajectory->samples());
        (*physical)[i] = std::make_shared<const ActionTrajectory>(std::move(*trajectory));
    }
    drivenTrajectories_ = std::move(physical);
    return true;
}
ActionFrame ActionSession::step(Vec3 position, Vec3 velocity, Vec3 acceleration, float timeStep) {
    ActionFrame result;
    if (completed_ && pending_) {
        if (!service_.completeAction(agent_,
                                     pending_->execution.id,
                                     pending_->execution.request,
                                     NavigationActionStatus::succeeded)) {
            result.failure = "action_acknowledgement";
            return result;
        }
        ++completedActions_;
        pending_.reset();
        trajectory_.reset();
        completed_ = false;
    }
    MovementState state;
    state.position = position;
    state.velocity = velocity;
    state.acceleration = acceleration;
    const auto output = service_.update(agent_, state, timeStep);
    result.message = output.message;
    if (output.state == NavigationServiceState::failed
        || output.state == NavigationServiceState::cancelled) {
        result.failure = "action_execution_failed";
        return result;
    }
    result.movement = output.movement;
    result.movement.valid = true;
    result.movement.reachedPathEnd = output.state == NavigationServiceState::succeeded;
    if (plan_)
        result.support = plan_->segment(output.segmentIndex);
    if (output.state != NavigationServiceState::executingTransition)
        return result;
    if (!pending_) {
        pending_ = service_.pendingAction(agent_);
        if (!pending_) {
            result.failure = "action_missing";
            return result;
        }
        trajectory_ = ActionTrajectory::build(pending_->execution.traversal,
                                              pending_->takeoff,
                                              pending_->landing,
                                              limits_,
                                              actor_,
                                              collision_,
                                              result.failure);
        if (!trajectory_)
            return result;
        approachFrom_ = position;
        approachDuration_ =
            (position - pending_->takeoff).length() / std::max(.1F, actor_.profile.maximumSpeed);
        if ((position - pending_->takeoff).length() > .1F || !result.support
            || !result.support->constraint()
            || !result.support->constraint()->permitsSegment(
                position, pending_->takeoff, result.support->clearanceRadius())) {
            result.failure = "action_takeoff_mismatch";
            return result;
        }
        elapsed_ = 0;
        trajectoryElapsed_ = 0;
    }
    elapsed_ += timeStep;
    if (elapsed_ < approachDuration_) {
        result.position =
            approachFrom_ + (pending_->takeoff - approachFrom_) * (elapsed_ / approachDuration_);
    } else {
        const float actionTime = std::min(timeStep, elapsed_ - approachDuration_);
        // A tick landing exactly on takeoff has not advanced the action clock yet.
        if (actionTime == 0) {
            result.position = pending_->takeoff;
        } else {
            const auto next = trajectory_->advance(trajectoryElapsed_, actionTime);
            if (!next) {
                result.failure = "action_clock_invalid";
                return result;
            }
            trajectoryElapsed_ = next->elapsedSeconds;
            result.position = next->state.position;
        }
    }
    result.movement.desiredVelocity = (*result.position - position) / timeStep;
    completed_ = trajectoryElapsed_ == trajectory_->duration();
    result.landed = completed_;
    const auto action = pending_->execution.traversal.action;
    result.message = action == ladderAction                      ? "Echelle"
                     : action == climbAction                     ? "Escalade"
                     : pending_->landing.z < pending_->takeoff.z ? "Chute"
                                                                 : "Saut";
    return result;
}
} // namespace bts_editor
