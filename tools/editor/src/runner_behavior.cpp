#include <beyond_the_stars/motion/avoidance/local_avoidance.h>
#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/navigation_planner.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <memory>
#include <utility>

#include <bts_editor/actor_body.h>
#include <bts_editor/agent_capabilities.h>
#include <bts_editor/behavior.h>
#include <bts_editor/document.h>
#include <bts_editor/runner.h>
#include <bts_editor/timing.h>

namespace bts_editor {
using namespace beyond_the_stars;
bool Runner::planLeg(ActorState& state, const ActorDefinition& definition, bool initial) {
    ++state.routeRevision;
    state.planningFailure.clear();
    const auto destination = state.targets.at(state.targetIndex);
    const auto origin = state.position;
    auto profile = definition.profile;
    profile.radius = bodyClearanceRadius(
        definition.body, profile.radius, profile.height, static_cast<bool>(ground_));
    QueryOptions options = definition.query;
    options.traversal.agentRadius = profile.radius;
    const auto started = std::chrono::steady_clock::now();
    state.route = state.groundProvider
                      ? state.groundProvider->findPath(state.position, destination, options)
                      : NavigationPlanner::findPath(*volume_, state.position, destination, options);
    state.queryMs = elapsedMilliseconds(started);
    if (initial && state.route && !state.route.path.points.empty())
        state.position = state.route.path.points.front().position;
    state.controller = MovementController(profile, definition.controller);
    state.runnable = false;
    state.arrived = false;
    state.preferred = {};
    if (state.route) {
        if (state.groundProvider && state.groundProvider != ground_.get()) {
            // A restrictive bake must not silently move a goal off a forbidden
            // ramp onto the floor beneath it. Compare against the scene's projection.
            const std::array endpoints{
                std::pair{origin, state.route.path.points.front().position},
                std::pair{destination, state.route.path.points.back().position}};
            for (const auto& [requested, projected] : endpoints) {
                const auto reference = ground_->estimatePath(requested, requested, options);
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
        if (!state.route.path.discontinuities.empty()) {
            state.planningFailure = "action_executor_missing";
            state.status = "Lien autorise, mais executeur physique de saut/chute absent";
            return false;
        }
        if (state.route.status == PathStatus::partial) {
            state.planningFailure = "partial_route";
            state.status = "Route partielle : destination non atteinte";
            return false;
        }
        const auto plan =
            ground_ ? MotionPlan::buildGround(state.route.path, profile.radius, profile.height)
                    : MotionPlan::buildConstrained(state.route.path,
                                                   std::make_shared<VolumeTrajectoryConstraint>(
                                                       volume_->immutableSnapshot()),
                                                   profile.radius);
        state.runnable = state.controller.setMotionPlan(plan);
    }
    state.status =
        state.runnable
            ? "Pret"
            : (state.route ? "Plan non executable : inspecter les liens/supports" : "Aucun chemin");
    if (ground_)
        debug_ = ground_->debugSnapshot();
    return state.runnable;
}
bool Runner::advanceBehavior(ActorState& state, const ActorDefinition& definition) {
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
    if (planLeg(state, definition, false))
        return true;
    if (!parkActor(state, definition))
        halted_ = true;
    return false;
}
bool Runner::parkActor(ActorState& state, const ActorDefinition& definition) {
    if (state.parked)
        return true;
    if (!avoidance_->removeAgent(state.avoidanceId))
        return false;
    if (!registerAvoidance(state, definition, false))
        return false;
    state.velocity = {};
    state.parked = true;
    return true;
}
bool Runner::registerAvoidance(ActorState& state, const ActorDefinition& definition, bool moving) {
    AvoidanceAgentSettings settings;
    settings.radius = definition.profile.radius;
    settings.shape =
        actorCollisionShape(definition.body, definition.profile.radius, definition.profile.height);
    settings.maximumSpeed = moving ? definition.profile.maximumSpeed : 0.F;
    state.avoidanceOffset = {0, 0, definition.profile.height * .5F};
    const auto id = avoidance_->addAgent(state.position + state.avoidanceOffset, settings);
    if (!id)
        return false;
    state.avoidanceId = *id;
    return true;
}
} // namespace bts_editor
