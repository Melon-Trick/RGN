#include <beyond_the_stars/motion/agent/agent_profile.h>
#include <beyond_the_stars/motion/avoidance/local_avoidance.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/navigation/providers/volume_navigation_provider.h>
#include <beyond_the_stars/planning/coordination/navigation_congestion.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>
#include <beyond_the_stars/world/volume/volume_build_settings.h>
#include <beyond_the_stars/world/volume/volume_builder.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>

#include <bts_editor/actors/behavior/behavior.h>
#include <bts_editor/actors/body.h>
#include <bts_editor/actors/dynamics.h>
#include <bts_editor/actors/serialization/actor_codec.h>
#include <bts_editor/body_audit.h>
#include <bts_editor/reporting/run_report.h>
#include <bts_editor/runner.h>
#include <bts_editor/runner_continuation.h>
#include <bts_editor/timing.h>

#include "bts_editor/actors/runtime/actor_state.h"
#include "bts_editor/avoidance/runtime.h"
#include "bts_editor/scene/document.h"

namespace bts_editor {
using namespace beyond_the_stars;
namespace {
using Clock = std::chrono::steady_clock;
} // namespace
bool Runner::current(const Document& document) const {
    return revision_ == document.revision;
}
bool Runner::rebuildPrepared(const Document& document, const RunnerContinuation* continuation) {
    if (continuation
        && (!document.reservationsEnabled
            || continuation->configuration_ != actorConfiguration(document.actors)
            || continuation->actors_.size() != document.actors.size())) {
        message = "Reprise refusee : configuration des agents modifiee";
        return false;
    }
    const auto start = Clock::now();
    buildMetrics = {};
    if (trafficWork_.valid()) {
        trafficWork_.wait();
        trafficWork_ = {};
    }
    nextGroupTrafficCheck_ = 0;
    routingBudget_.reset();
    if (document.retainedRoutingBudgetBytes) {
        for (const auto& seed : routingSeeds_)
            if (seed && seed->settings.memoryBudget
                && seed->settings.memoryBudget->maximum() == document.retainedRoutingBudgetBytes) {
                routingBudget_ = seed->settings.memoryBudget;
                break;
            }
        if (!routingBudget_)
            routingBudget_ =
                std::make_shared<RetainedMemoryBudget>(document.retainedRoutingBudgetBytes);
    }
    lastGroupTrafficSwitch_ = -std::numeric_limits<double>::infinity();
    actors_.clear();
    ground_.reset();
    report_ = {};
    timeline_.clear();
    reportRevision_ = document.revision;
    bodyAudit_.reset();
    volume_.reset();
    agentGround_.clear();
    debug_ = {};
    groundInspection_ = {};
    volumeInspection_ = {};
    revision_ = std::numeric_limits<std::uint64_t>::max();
    const auto uses = [&](NavDomain domain) {
        return std::ranges::any_of(document.actors, [domain](const auto& actor) {
            return actor.enabled && actor.navigationDomain == domain;
        });
    };
    if (uses(navigation_domains::ground) || document.actors.empty()) {
        auto settings = document.ground;
        for (const auto& actor : document.actors) {
            if (!actor.enabled || actor.navigationDomain != navigation_domains::ground)
                continue;
            settings.agentRadius = std::max(
                settings.agentRadius,
                bodyClearanceRadius(actor.body, actor.profile.radius, actor.profile.height, true));
            settings.agentHeight = std::max(settings.agentHeight, actor.profile.height);
        }
        ground_ = std::make_shared<GroundNavigationProvider>();
        const auto result =
            ground_->build(TriangleSoup(document.triangles), document.bounds(), settings);
        buildMetrics.groundMs = elapsedMilliseconds(start);
        buildMetrics.groundStages = result.field.timings;
        message = result.message;
        if (!result) {
            report_.error = result.message;
            ground_.reset();
            buildMs = elapsedMilliseconds(start);
            return false;
        }
        const auto agentsStarted = Clock::now();
        if (!buildAgentGround(document, settings)) {
            report_.error = message;
            buildMs = elapsedMilliseconds(start);
            return false;
        }
        buildMetrics.agentGroundMs = elapsedMilliseconds(agentsStarted);
    }
    if (uses(navigation_domains::volume)) {
        const auto volumeStarted = Clock::now();
        VolumeBuildSettings settings;
        settings.voxelSize = document.voxelSize;
        const auto result =
            VolumeBuilder{}.build(document.bounds(), TriangleSoup(document.triangles), settings);
        buildMetrics.volumeMs = elapsedMilliseconds(volumeStarted);
        message = result.message;
        if (!result) {
            report_.error = result.message;
            buildMs = elapsedMilliseconds(start);
            return false;
        }
        volume_ = result.volume;
    }
    const auto debugStarted = Clock::now();
    if (volume_)
        volumeInspection_ = VolumeNavigationProvider(volume_).inspect(document.inspection);
    if (ground_) {
        groundInspection_ = ground_->inspect(document.inspection);
    }
    buildMetrics.debugMs = elapsedMilliseconds(debugStarted);
    const auto collisionStarted = Clock::now();
    try {
        bodyAudit_ = std::make_shared<BodyAudit>(document.triangles);
    } catch (const std::exception& error) {
        report_.error = error.what();
        message = report_.error;
        buildMs = elapsedMilliseconds(start);
        return false;
    }
    buildMetrics.collisionMs = elapsedMilliseconds(collisionStarted);
    revision_ = document.revision;
    const auto planningStarted = Clock::now();
    const auto result = reset(document, continuation);
    buildMetrics.planningMs = elapsedMilliseconds(planningStarted);
    buildMs = elapsedMilliseconds(start);
    return result;
}
bool Runner::reset(const Document& document) {
    return reset(document, nullptr);
}
bool Runner::reset(const Document& document, const RunnerContinuation* continuation) {
    cancelIntentStep();
    if (!current(document)) {
        return false;
    }
    framePublication_ = {};
    intentCancellation_->store(false, std::memory_order_relaxed);
    AvoidanceSettings settings;
    settings.timeStep = timeStep;
    avoidanceRuntime_ = createOrcaRuntime(settings);
    actors_.clear();
    seconds = continuation ? continuation->seconds_ : 0;
    actorConfiguration_ = actorConfiguration(document.actors);
    continuationSupported_ = document.reservationsEnabled;
    for (const auto& actor : document.actors) {
        const auto& policy = actor.query.policies;
        if (policy.generic || policy.queryFilter || policy.heuristicCalculator
            || policy.traversalCostCalculator)
            continuationSupported_ = false;
    }
    if (continuation && !continuationSupported_) {
        message = "Reprise refusee : politique externe";
        return false;
    }
    minimumSeparation = std::numeric_limits<float>::infinity();
    blockedSteps = 0;
    halted_ = false;
    traffic_.reset();
    trafficCollections = 0;
    nextTrafficCollection_ = 0;
    for (const auto& definition : document.actors) {
        ActorState state;
        state.groundProvider =
            ground_ && definition.navigationDomain == navigation_domains::ground
                ? (agentGround_.at(actors_.size()) ? agentGround_.at(actors_.size())->provider
                                                   : ground_)
                : nullptr;
        state.position = definition.start;
        if (definition.enabled)
            state.targets = behaviorTargets(definition.behavior, definition.start, definition.goal);
        if (continuation) {
            const auto& observed = continuation->actors_[actors_.size()];
            state.position = observed.movement.position;
            state.velocity = observed.movement.velocity;
            state.acceleration = observed.movement.acceleration;
            state.dynamics.motion.state.transform.forward = observed.movement.forward;
            state.dynamics.motion.state.transform.up = observed.movement.up;
            state.physicalSupport = observed.movement.support;
            if (observed.dynamics)
                state.dynamics = *observed.dynamics;
            state.targets = observed.targets;
            state.targetIndex = observed.targetIndex;
            state.completedLegs = observed.completedLegs;
            state.completedCycles = observed.completedCycles;
            state.previousActions = observed.completedActions;
            state.waitRemaining = observed.waitRemaining;
            state.formationSlot = observed.formationSlot;
        }
        actors_.push_back(std::move(state));
    }
    if (document.trafficEnabled) {
        if (!document.trafficSettings.valid()) {
            message = "Configuration de trafic invalide";
            return false;
        }
        traffic_ = std::make_shared<NavigationCongestion>(document.trafficSettings);
        if (!collectTraffic(document))
            return false;
    }
    for (std::size_t i = 0; i < actors_.size(); ++i) {
        auto& state = actors_[i];
        const auto& definition = document.actors[i];
        if (!definition.enabled) {
            state.status = "Desactive";
            continue;
        }
        if (state.targets.empty())
            state.status = "Immobile";
        else
            static_cast<void>(planLeg(state, definition, document, continuation == nullptr));
        try {
            if (!models_)
                throw std::invalid_argument("Registre dynamique absent");
            state.model = resolveModel(definition.dynamics, *models_);
            state.dynamics.motion.state.transform.translation = state.position;
            if (!continuation) {
                state.dynamics.motion.state.transform.forward = definition.dynamics.forward;
                state.dynamics.motion.state.transform.up = definition.dynamics.up;
            }
        } catch (const std::exception& error) {
            state.runnable = false;
            state.planningFailure = "dynamics_unavailable";
            state.status = error.what();
        }
        if (continuation) {
            state.arrived = continuation->actors_[i].arrived;
            state.parked = continuation->actors_[i].parked;
        }
    }
    if (!prepareFormation(document)) {
        resetReport(document);
        halted_ = true;
        report_.stopped = true;
        report_.error = message;
        return false;
    }
    for (std::size_t i = 0; i < actors_.size(); ++i) {
        auto& state = actors_[i];
        if (document.actors[i].enabled
            && !registerAvoidance(state, document.actors[i], state.runnable && !state.parked)) {
            message = "Creation avoidance refusee";
            return false;
        }
        state.trail.push_back(state.position);
    }
    if (ground_)
        debug_ = ground_->debugSnapshot();
    message = "Navigation reconstruite";
    resetReport(document);
    timeline_.clear();
    bool reserved = prepareReservations(document, continuation != nullptr);
    while (!reserved && nextFormation(document)) {
        halted_ = false;
        resetReport(document);
        reserved = prepareReservations(document, continuation != nullptr);
    }
    formationMatching_.reset();
    if (!reserved && !report_.failed())
        return false;
    timeline_.record(actors_, report_.steps, seconds);
    return true;
}
bool Runner::step(const Document& document) {
    if (!current(document)) {
        cancelIntentStep();
        return false;
    }
    report_.stopped = false;
    try {
        if (stepFrame(document))
            return true;
    } catch (const std::exception& error) {
        cancelIntentStep();
        message = error.what();
        halted_ = true;
    }
    report_.stopped = true;
    if (!report_.failed())
        report_.error = "Execution interrompue : " + message;
    return false;
}
bool Runner::stepFrame(const Document& document) {
    if (halted_ || !current(document) || !avoidanceRuntime_
        || actors_.size() != document.actors.size())
        return false;
    const auto started = Clock::now();
    if (intentBusy()) {
        if (!intentStep_->ready())
            return true;
        framePublication_.resume(actors_);
        if (!stepAvoidance(document))
            return false;
        return finishActorFrame(document, started);
    }
    if (document.formation.enabled && document.formation.moving)
        return stepMovingFormation(document);
    if (trafficBusy() && !finishReservedTraffic(document))
        return true;
    if (!maintainReservations(document))
        return false;
    if (traffic_ && seconds >= nextTrafficCollection_ && !collectTraffic(document))
        return false;
    if (document.groupTraffic.enabled && reconsiderReservedTraffic(document, asynchronousTraffic_)
        && trafficBusy())
        return true;
    if (asynchronousIntents_)
        framePublication_.capture(actors_);
    if (!prepareActorCommands(document))
        return false;
    // In mixed scenes the volume's voxel padding must not clamp grounded bodies.
    // All neighbours share the reciprocal broad phase; retained support is checked per member.
    if (!stepAvoidance(document))
        return false;
    if (intentBusy()) {
        framePublication_.suspend(actors_);
        return true;
    }
    return finishActorFrame(document, started);
}

} // namespace bts_editor
