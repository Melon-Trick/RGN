#include <beyond_the_stars/motion/agent/agent_profile.h>
#include <beyond_the_stars/motion/following/navigation_progress_monitor.h>
#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/planning/core/navigation_planner.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>
#include <beyond_the_stars/world/volume/volume_builder.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <ratio>
#include <utility>

#include <bts_editor/runner.h>

#include "beyond_the_stars/motion/avoidance/local_avoidance.h"
#include "beyond_the_stars/motion/control/movement_controller.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/navigation/ground/ground_navigation_provider.h"
#include "beyond_the_stars/world/geometry/triangle_soup.h"
#include "beyond_the_stars/world/volume/volume_build_settings.h"
#include "bts_editor/document.h"

namespace bts_editor {
using namespace beyond_the_stars;
namespace {
using Clock = std::chrono::steady_clock;
double elapsed(Clock::time_point start) {
    return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}
} // namespace
bool Runner::current(const Document& document) const {
    return revision_ == document.revision;
}
bool Runner::rebuild(const Document& document) {
    const auto start = Clock::now();
    ground_.reset();
    volume_.reset();
    actors_.clear();
    debug_ = {};
    voxels_.clear();
    revision_ = std::numeric_limits<std::uint64_t>::max();
    if (document.groundMode) {
        auto settings = document.ground;
        for (const auto& actor : document.actors) {
            if (!actor.enabled)
                continue;
            settings.agentRadius = std::max(settings.agentRadius, actor.profile.radius);
            settings.agentHeight = std::max(settings.agentHeight, actor.profile.height);
        }
        ground_ = std::make_unique<GroundNavigationProvider>();
        const auto result =
            ground_->build(TriangleSoup(document.triangles), document.bounds(), settings);
        message = result.message;
        if (!result) {
            ground_.reset();
            buildMs = elapsed(start);
            return false;
        }
    } else {
        VolumeBuildSettings settings;
        settings.voxelSize = document.voxelSize;
        const auto result =
            VolumeBuilder{}.build(document.bounds(), TriangleSoup(document.triangles), settings);
        message = result.message;
        if (!result) {
            buildMs = elapsed(start);
            return false;
        }
        volume_ = result.volume;
        voxels_ = volume_->occupiedVoxels();
    }
    buildMs = elapsed(start);
    revision_ = document.revision;
    return reset(document);
}
bool Runner::reset(const Document& document) {
    if (!current(document))
        return false;
    AvoidanceSettings settings;
    settings.timeStep = timeStep;
    avoidance_ = std::make_unique<LocalAvoidanceSystem>(settings);
    actors_.clear();
    seconds = 0;
    minimumSeparation = std::numeric_limits<float>::infinity();
    blockedSteps = 0;
    halted_ = false;
    for (const auto& definition : document.actors) {
        ActorState state;
        state.position = definition.start;
        if (!definition.enabled) {
            state.status = "Desactive";
            actors_.push_back(std::move(state));
            continue;
        }
        QueryOptions options = definition.query;
        options.traversal.agentRadius = definition.profile.radius;
        const auto started = Clock::now();
        state.route =
            ground_
                ? ground_->findPath(definition.start, definition.goal, options)
                : NavigationPlanner::findPath(*volume_, definition.start, definition.goal, options);
        state.queryMs = elapsed(started);
        if (state.route && !state.route.path.points.empty())
            state.position = state.route.path.points.front().position;
        const auto& profile = definition.profile;
        state.controller = MovementController(profile, definition.controller);
        if (state.route) {
            const auto plan =
                ground_ ? MotionPlan::buildGround(
                              state.route.path, definition.profile.radius, profile.height)
                        : MotionPlan::buildConstrained(state.route.path,
                                                       std::make_shared<VolumeTrajectoryConstraint>(
                                                           volume_->immutableSnapshot()),
                                                       definition.profile.radius);
            state.runnable = state.controller.setMotionPlan(plan);
        }
        state.status = state.runnable
                           ? "Pret"
                           : (state.route ? "Plan non executable : inspecter les liens/supports"
                                          : "Aucun chemin");
        AvoidanceAgentSettings agent;
        agent.radius = definition.profile.radius;
        agent.maximumSpeed = state.runnable ? definition.profile.maximumSpeed : 0.F;
        const auto id = avoidance_->addAgent(state.position, agent);
        if (!id) {
            message = "Creation avoidance refusee";
            return false;
        }
        state.avoidanceId = *id;
        state.trail.push_back(state.position);
        actors_.push_back(std::move(state));
    }
    if (ground_)
        debug_ = ground_->debugSnapshot();
    message = "Navigation reconstruite";
    return true;
}
bool Runner::step(const Document& document) {
    if (halted_ || !current(document) || !avoidance_ || actors_.size() != document.actors.size())
        return false;
    const auto started = Clock::now();
    for (auto& actor : actors_) {
        if (!actor.runnable || actor.arrived) {
            static_cast<void>(avoidance_->setPreferredVelocity(actor.avoidanceId, {}));
            continue;
        }
        MovementState observation;
        observation.position = actor.position;
        observation.velocity = actor.velocity;
        const auto command = actor.controller.update(observation, timeStep);
        if (!command.valid) {
            actor.status = "Commande invalide";
            actor.runnable = false;
            actor.preferred = {};
            halted_ = true;
            message = "Commande invalide : reset necessaire";
            return false;
        } else {
            actor.preferred = command.desiredVelocity;
            actor.arrived = command.reachedPathEnd;
            actor.status = actor.arrived ? "Arrive" : "En mouvement";
            if (!actor.arrived
                && actor.controller.progress().status == NavigationProgressStatus::stalled)
                actor.status = "Bloque : progression nulle";
        }
        if (!avoidance_->setPreferredVelocity(actor.avoidanceId,
                                              actor.arrived ? Vec3{} : actor.preferred))
            return false;
    }
    if (!(volume_ ? avoidance_->step(*volume_) : avoidance_->step()))
        return false;
    // Validate the entire candidate frame before publishing any actor position.
    // A rejected step halts the session: ORCA state must be reset before resuming.
    for (auto& actor : actors_) {
        if (!actor.runnable)
            continue;
        const auto next = avoidance_->position(actor.avoidanceId);
        const auto velocity = avoidance_->velocity(actor.avoidanceId);
        if (!next || !velocity)
            return false;
        const auto* plan = actor.controller.motionPlan();
        const auto* constraint = plan ? plan->constraint() : nullptr;
        if (!constraint
            || !constraint->permitsSegment(actor.position, *next, plan->clearanceRadius())) {
            for (auto& stopped : actors_)
                stopped.velocity = {};
            actor.status = "Arret : sortie du support";
            ++blockedSteps;
            halted_ = true;
            message = "Pas refuse hors support : reset necessaire";
            stepMs = elapsed(started);
            return false;
        }
    }
    for (auto& actor : actors_) {
        if (!actor.runnable)
            continue;
        actor.position = *avoidance_->position(actor.avoidanceId);
        actor.velocity = *avoidance_->velocity(actor.avoidanceId);
        if (actor.trail.size() < 10'000)
            actor.trail.push_back(actor.position);
    }
    for (std::size_t i = 0; i < actors_.size(); ++i)
        for (std::size_t j = i + 1; j < actors_.size(); ++j) {
            if (!document.actors[i].enabled || !document.actors[j].enabled)
                continue;
            const auto separation = distance(actors_[i].position, actors_[j].position)
                                    - document.actors[i].profile.radius
                                    - document.actors[j].profile.radius;
            minimumSeparation = std::min(minimumSeparation, separation);
        }
    seconds += timeStep;
    stepMs = elapsed(started);
    return true;
}
} // namespace bts_editor
