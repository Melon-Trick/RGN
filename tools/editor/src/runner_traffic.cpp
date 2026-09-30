#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <limits>
#include <new>
#include <utility>
#include <vector>

#include <bts_editor/actors/body.h>
#include <bts_editor/runner.h>
#include <bts_editor/timing.h>

#include "beyond_the_stars/motion/control/navigation_traffic_arbitration.h"
#include "beyond_the_stars/navigation/foundation/navigation_domain.h"
#include "beyond_the_stars/planning/coordination/navigation_congestion.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/world/geometry/trajectory_constraint.h"
#include "bts_editor/scene/document.h"

namespace bts_editor {
void Runner::reconsiderTraffic(ActorState& state,
                               const ActorDefinition& definition,
                               const Document& document) {
    using namespace beyond_the_stars;
    const auto& settings = definition.traffic;
    if (state.reservation || !settings.enabled || !traffic_ || seconds < state.nextTrafficCheck
        || seconds - state.lastTrafficSwitch < settings.cooldownSeconds)
        return;
    state.nextTrafficCheck = seconds + settings.intervalSeconds;
    state.trafficResult = {};
    ++state.trafficChecks;
    const auto started = std::chrono::steady_clock::now();
    const auto evaluate = [&] {
        auto& result = state.trafficResult;
        if (!settings.valid()) {
            result.decision = NavigationTrafficDecision::failed;
            result.status = PathStatus::invalidRequest;
            return;
        }
        // External callbacks may carry edge-reference semantics. This Studio adapter cannot
        // recompose them for a forecast; Engine supports composition in its retained query path.
        if (state.reservation || definition.query.policies.generic) {
            result.decision = NavigationTrafficDecision::unsupported;
            return;
        }
        if (state.actions && !state.actions->canWait())
            return;
        const auto revision = document.revision;
        const auto routeRevision = state.routeRevision;
        auto captured = traffic_->capture();
        if (!captured)
            return;
        auto candidateDefinition = definition;
        candidateDefinition.query.policies.generic = captured;
        ActorState candidate;
        candidate.position = state.position;
        candidate.velocity = state.velocity;
        candidate.acceleration = state.acceleration;
        candidate.model = state.model;
        candidate.dynamics = state.dynamics;
        candidate.physicalSupport = state.physicalSupport;
        candidate.groundProvider = state.groundProvider;
        candidate.targets = {state.targets.at(state.targetIndex)};
        if (!planLeg(candidate, candidateDefinition, document, false, false)) {
            result.decision = NavigationTrafficDecision::failed;
            result.status = candidate.route.status == PathStatus::success ? PathStatus::noPath
                                                                          : candidate.route.status;
            return;
        }
        const auto timing = NavigationMotionScheduleSettings{}
                                .step(settings.forecastTimeStep)
                                .steps(settings.maximumForecastSteps)
                                .hold(double(settings.forecastTimeStep));
        std::vector<TrajectoryConstraintStamp> currentStamps, candidateStamps;
        const auto currentSchedule = state.reservationSchedule(
            definition, timing, nullptr, &currentStamps, definition.query.execution);
        const auto candidateSchedule = candidate.reservationSchedule(
            candidateDefinition, timing, nullptr, &candidateStamps, definition.query.execution);
        const auto goal = state.targets.at(state.targetIndex);
        result = compareTrafficForecasts(
            {currentSchedule, currentStamps, definition.profile.maximumSpeed, goal},
            {candidateSchedule, candidateStamps, definition.profile.maximumSpeed, goal},
            *captured,
            settings,
            definition.query.execution);
        if (result.decision != NavigationTrafficDecision::replaced)
            return;
        if (!current(document) || document.revision != revision
            || state.routeRevision != routeRevision
            || definition.query.execution.cancellationRequested()
            || std::chrono::steady_clock::now() >= definition.query.execution.deadline) {
            result.decision = NavigationTrafficDecision::failed;
            result.status =
                definition.query.execution.cancellationRequested() ? PathStatus::cancelled
                : std::chrono::steady_clock::now() >= definition.query.execution.deadline
                    ? PathStatus::timedOut
                    : PathStatus::staleVolume;
            return;
        }
        if (state.actions)
            state.previousActions += state.actions->completedActions();
        state.actions = std::move(candidate.actions);
        state.actionPosition.reset();
        state.actionState.reset();
        state.actionSupport.reset();
        state.landed = false;
        state.controller = std::move(candidate.controller);
        state.route = std::move(candidate.route);
        state.effectiveQuery = std::move(candidate.effectiveQuery);
        state.preview = std::move(candidate.preview);
        state.queryMs = candidate.queryMs;
        ++state.routeRevision;
        ++state.trafficSwitches;
        state.lastTrafficSwitch = seconds;
    };
    try {
        evaluate();
    } catch (const std::bad_alloc&) {
        state.trafficResult.decision = NavigationTrafficDecision::failed;
        state.trafficResult.status = PathStatus::budgetExceeded;
    } catch (const std::exception&) {
        state.trafficResult.decision = NavigationTrafficDecision::failed;
        state.trafficResult.status = PathStatus::invalidRequest;
    }
    state.trafficMs = elapsedMilliseconds(started);
}
bool Runner::collectTraffic(const Document& document) {
    if (!traffic_ || !std::isfinite(document.trafficPadding) || document.trafficPadding < 0
        || !std::isfinite(document.trafficPressure) || document.trafficPressure < 0
        || !std::isfinite(document.trafficInterval) || document.trafficInterval <= 0
        || document.trafficSettings.scope != beyond_the_stars::CongestionScope::world
        || document.revision == std::numeric_limits<std::uint64_t>::max()) {
        message = "Configuration de trafic invalide";
        return false;
    }
    std::vector<beyond_the_stars::NavigationCongestionObservation> rows;
    rows.reserve(document.actors.size());
    for (std::size_t i = 0; i < document.actors.size(); ++i) {
        const auto& definition = document.actors[i];
        if (!definition.enabled)
            continue;
        const auto position = actors_.at(i).position;
        rows.push_back({i + 1,
                        actorBounds(position, definition.profile.radius, definition.profile.height)
                            .expanded(document.trafficPadding),
                        document.trafficPressure,
                        seconds});
    }
    if (!traffic_->collect({beyond_the_stars::navigation_domains::ground, 1, document.revision + 1},
                           seconds,
                           rows)) {
        message = "Collecte de trafic refusee";
        return false;
    }
    ++trafficCollections;
    nextTrafficCollection_ = seconds + document.trafficInterval;
    return true;
}
} // namespace bts_editor
