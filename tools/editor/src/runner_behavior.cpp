#include <rgn/motion/avoidance/avoidance_settings.h>
#include <rgn/motion/avoidance/local_avoidance.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <memory>
#include <utility>

#include <rgn_editor/actors/behavior/behavior.h>
#include <rgn_editor/actors/body.h>
#include <rgn_editor/actors/capabilities.h>
#include <rgn_editor/actors/dynamics.h>
#include <rgn_editor/body_audit.h>
#include <rgn_editor/ground_motion.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/timing.h>

#include "rgn_editor/action_session.h"
#include "rgn_editor/actors/definition.h"
#include "rgn_editor/actors/runtime/actor_state.h"
#include "rgn_editor/motion_preview.h"

namespace rgn_editor {
using namespace rgn;
bool Runner::planLeg(ActorState& state,
                     const ActorDefinition& definition,
                     const Document& document,
                     bool initial,
                     bool captureTraffic) {
    ++state.routeRevision;
    state.nextTrafficCheck = seconds + definition.traffic.intervalSeconds;
    state.planningFailure.clear();
    state.preview.reset();
    state.effectiveQuery.reset();
    if (state.actions)
        state.previousActions += state.actions->completedActions();
    state.actions.reset();
    state.runnable = false;
    state.arrived = false;
    state.preferred = {};
    if (!definition.profile.supports(definition.navigationDomain)
        || (definition.navigationDomain != navigation_domains::ground
            && definition.navigationDomain != navigation_domains::volume)
        || (!state.groundProvider && definition.navigationDomain == navigation_domains::ground)
        || (!navigation_.volume && definition.navigationDomain == navigation_domains::volume)) {
        state.route = {};
        state.planningFailure = "domain_denied";
        state.status = "Deplacement non autorise ou domaine indisponible";
        return false;
    }
    const auto destination = state.targets.at(state.targetIndex);
    const auto origin = state.position;
    auto profile = definition.profile;
    profile.radius = bodyClearanceRadius(
        definition.body, profile.radius, profile.height, static_cast<bool>(state.groundProvider));
    QueryOptions options = definition.query;
    if (captureTraffic && traffic_ && !traffic_->empty())
        options.policies.generic = traffic_->capture(options.policies.generic);
    options.traversal.agentRadius = profile.radius;
    definition.controller.motionPlan.routing.apply(options, profile.radius);
    options.trajectory.maximumSpeed = profile.maximumSpeed;
    options.trajectory.maximumLateralAcceleration = profile.maximumAcceleration;
    state.effectiveQuery = options.pathPolicy();
    const auto started = std::chrono::steady_clock::now();
    state.route = findRoute(state, definition, destination, options);
    state.queryMs = elapsedMilliseconds(started);
    if (!state.route) {
        state.planningFailure = state.route.status == PathStatus::budgetExceeded
                                    ? "route_budget_exceeded"
                                    : "route_unavailable";
        state.status = state.route.message;
    }
    if (initial && state.route && !state.route.path.points.empty())
        state.position = state.route.path.points.front().position;
    auto controllerSettings = definition.controller;
    if (state.route && document.formation.enabled && !document.formation.moving
        && state.formationSlot != 0) {
        // A formation slot is a ball around the requested world point. Ground projection
        // moves the controller's endpoint; reserve that displacement inside the original
        // arrival radius so every accepted endpoint remains inside the requested slot.
        const auto radius = controllerSettings.arrivalTolerance > 0
                                ? controllerSettings.arrivalTolerance
                                : controllerSettings.waypointTolerance;
        const auto projection = distance(destination, state.route.path.points.back().position);
        if (projection >= radius) {
            state.planningFailure = "formation_slot_projection";
            state.status = "Formation : projection hors de la place demandee";
            state.route.status = PathStatus::noPath;
            return false;
        }
        controllerSettings.arrivalTolerance = radius - projection;
    }
    state.controller = MovementController(profile, controllerSettings);
    state.endpointControllerStorage.reset();
    if (state.route) {
        if (state.groundProvider && state.groundProvider != navigation_.ground) {
            // A restrictive bake must not silently move a goal off a forbidden
            // ramp onto the floor beneath it. Compare against the scene's projection.
            const std::array endpoints{
                std::pair{origin, state.route.path.points.front().position},
                std::pair{destination, state.route.path.points.back().position}};
            for (const auto& [requested, projected] : endpoints) {
                const auto reference =
                    navigation_.ground->estimatePath(requested, requested, options);
                if (reference
                    && (reference.endpoint - projected).length()
                           > reference.endpointProjectionTolerance) {
                    state.planningFailure = "capability_projection";
                    state.status = "Capacites : depart ou cible hors de la surface autorisee";
                    return false;
                }
            }
        }
        if (state.groundProvider && !definition.capabilities.allows(state.route.path)) {
            state.planningFailure = "capability_denied";
            state.status = "Trajet refuse : capacite de marche/saut/chute interdite";
            return false;
        }
        if (state.route.status == PathStatus::partial) {
            state.planningFailure = "partial_route";
            state.status = "Route partielle : destination non atteinte";
            return false;
        }
        if (state.route.path.discontinuities.empty()) {
            const auto plan =
                state.groundProvider
                    ? prepareGroundMotion(
                          state.route.path,
                          definition,
                          profile.radius,
                          definition.capabilities.groundSettings(document.ground).maximumClimb,
                          bodyAudit_,
                          definition.controller.motionPlan)
                    : MotionPlan::buildConstrained(state.route.path,
                                                   std::make_shared<VolumeTrajectoryConstraint>(
                                                       navigation_.volume->immutableSnapshot()),
                                                   profile.radius,
                                                   definition.controller.motionPlan);
            state.runnable = state.controller.setMotionPlan(plan);
        }
    }
    if (state.groundProvider && definition.capabilities.walk
        && (definition.dynamics.kind == DynamicsKind::kinematic || !state.route
            || !state.route.path.discontinuities.empty())
        && (!state.route.path.discontinuities.empty() || definition.capabilities.climb
            || definition.capabilities.ladder)) {
        // Borrow the concrete query contract here, at composition; facade
        // headers keep it opaque. Preserve the original reference category
        // and the session's existing ownership/lifetime rules.
        BodyAudit& collision = *bodyAudit_;
        state.actions =
            std::make_unique<ActionSession>(state.groundProvider, document, definition, collision);
        state.runnable = state.actions->plan(origin, destination, options);
        state.route = state.actions->route();
        state.queryMs = elapsedMilliseconds(started);
        state.planningFailure = state.actions->failure();
        if (initial && state.route && !state.route.path.points.empty())
            state.position = state.route.path.points.front().position;
        if (!state.runnable) {
            state.status =
                state.actions->message().empty() ? state.planningFailure : state.actions->message();
            return false;
        }
    }
    if (definition.dynamics.kind != DynamicsKind::kinematic && !definition.dynamics.actionMotion
        && (state.actions || !state.route.path.discontinuities.empty())) {
        state.runnable = false;
        state.planningFailure = "dynamics_action_unsupported";
        state.status = "Franchissement incompatible avec ce modele dynamique";
        return false;
    }
    if (state.runnable) {
        state.preview = captureMotionPreview(state.actions ? state.actions->motionPlan()
                                                           : state.controller.motionPlan());
        state.finishRouteObservation();
    }
    state.status = state.runnable
                       ? "Pret"
                       : (state.route ? "Plan non executable : inspecter les liens/supports"
                                      : state.route.message);
    if (navigation_.ground)
        navigation_.debug = navigation_.ground->debugSnapshot();
    return state.runnable;
}
bool Runner::advanceBehavior(ActorState& state,
                             const ActorDefinition& definition,
                             const Document& document) {
    if (!definition.behavior.repeats()
        || (definition.behavior.cycles > 0
            && state.completedCycles >= static_cast<std::size_t>(definition.behavior.cycles)))
        return false;
    if (state.waitRemaining > 0) {
        state.waitRemaining = std::max(0.F, state.waitRemaining - timeStep);
        state.status = "Pause au point";
        return false;
    }
    state.targetIndex = (state.targetIndex + 1) % state.targets.size();
    if (planLeg(state, definition, document, false))
        return true;
    if (!parkActor(state, definition))
        halted_ = true;
    return false;
}
bool Runner::parkActor(ActorState& state, const ActorDefinition& definition) {
    if (state.parked)
        return true;
    if (!avoidanceRuntime_->solver().removeAgent(state.avoidanceId))
        return false;
    if (!registerAvoidance(state, definition, false))
        return false;
    state.velocity = {};
    if (state.model) {
        // A host parking hold is admitted only below the explicit arrival speed threshold.
        state.dynamics.motion.state.linearVelocity = {};
        state.dynamics.motion.state.angularVelocity = {};
    }
    state.parked = true;
    return true;
}
bool Runner::registerAvoidance(ActorState& state, const ActorDefinition& definition, bool moving) {
    AvoidanceAgentSettings settings;
    settings.radius = definition.profile.radius;
    settings.shape =
        actorCollisionShape(definition.body, definition.profile.radius, definition.profile.height);
    settings.maximumSpeed = moving ? definition.profile.maximumSpeed : 0.F;
    if (state.groundProvider)
        settings.velocityPlaneNormal = {0, 0, 1};
    state.avoidanceOffset = {0, 0, definition.profile.height * .5F};
    const auto id =
        avoidanceRuntime_->solver().addAgent(state.position + state.avoidanceOffset, settings);
    if (!id)
        return false;
    state.avoidanceId = *id;
    return true;
}
} // namespace rgn_editor
