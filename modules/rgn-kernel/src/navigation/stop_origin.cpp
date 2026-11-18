// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/navigation.h>
#include <rgn/navigation/regional_route.h>
#include "detail/stopped_observation.h"
#include <cmath>
#include <utility>

namespace rgn {
namespace {
NavigationProblem checkedStop(const std::optional<NavigationStop>& proof,
                              const MovementObservation& observation,
                              const std::optional<NavigationStopConnector>& connector,
                              MovementBody body) noexcept {
    if (!proof || proof->observation().body.value != body.value
        || observation.body.value != body.value)
        return {NavigationIssue::invalidInput};
    if (!navigation_detail::confirmsStoppedDeparture(
            proof->observation(), observation, connector.has_value()))
        return {NavigationIssue::stale, SearchSourceStatus::stale};
    if (connector
        && (!connector->model || connector->model.use_count() == 0
            || !std::isfinite(connector->duration) || connector->duration <= 0))
        return {NavigationIssue::invalidInput,
                SearchSourceStatus::ready,
                SearchCreationStatus::ready,
                MovementStatus::invalidInput};
    return {};
}
}
std::optional<NavigationStop> NavigationStop::capture(const MovementExecution& previous) noexcept {
    const auto stopped = previous.stopped();
    if (!stopped)
        return {};
    return NavigationStop(*stopped, previous.executionRevision());
}
std::optional<NavigationPartialContinuation>
NavigationPartialContinuation::capture(const MovementExecution& execution) noexcept {
    // O(1) fixed observation and shared goal, without a host call or new storage.
    const auto& observed = execution.observed_;
    if (!execution.partialGoal_ || execution.phase_ != ExecutionPhase::completed
        || execution.authority_ != ExecutionAuthority::notOwned || execution.pending_ || !observed
        || observed->owner || !observed->state.velocity.finite()
        || observed->state.velocity.length() > execution.settings_.velocityTolerance)
        return {};
    return NavigationPartialContinuation(NavigationStop(*observed, execution.executionRevision()),
                                         execution.partialGoal_);
}
AgentPlanRequest&
AgentPlanRequest::afterStop(std::optional<NavigationStop> proof,
                            MovementObservation observation,
                            std::optional<NavigationStopConnector> connector) noexcept {
    // Fixed observation/identity/one model owner: O(1) time/new storage, no
    // graph, profile, history or previous authority retained. Pin the old model
    // through publication; its final retirement/host costs are separate.
    auto previous = stopped_;
    stopped_ = StoppedInput{checkedStop(proof, observation, connector, body_),
                            observation,
                            proof ? proof->executionRevision() : SourceRevision{},
                            std::move(connector),
                            {}};
    return *this;
}
AgentPlanRequest&
AgentPlanRequest::resume(std::optional<NavigationPartialContinuation> continuation,
                         MovementObservation observation,
                         std::optional<NavigationStopConnector> connector) noexcept {
    // Preserve the old connector owner until both the goal and stop are published.
    auto previous = stopped_;
    if (!continuation) {
        goal_.reset();
        return afterStop({}, observation, std::move(connector));
    }
    const auto& goal = continuation->goal_;
    afterStop(continuation->stop(), observation, std::move(connector));
    goal_ = Endpoint{goal->local, goal->domain};
    stopped_->partialGoal = goal;
    return *this;
}
NavigationProblem NavigationBuilder::checkRegionalStop(const RegionalStopOrigin& departure,
                                                       SourceRevision worldRevision,
                                                       WorkBudget& work,
                                                       StoppedDeparture& accepted) const noexcept {
    if (!body_)
        return {NavigationIssue::invalidInput};
    const auto proof = NavigationStop::capture(departure.previous);
    const auto problem = checkedStop(proof, departure.observation, departure.connector, *body_);
    if (problem.issue != NavigationIssue::none)
        return problem;
    if (departure.observation.source != worldRevision)
        return {NavigationIssue::stale, SearchSourceStatus::stale};
    if (departure.connector && configuration_) {
        const auto selection = checkRegionalMovementSelection(
            *configuration_, *departure.connector->model, departure.connector->duration, work);
        if (selection != SearchSourceStatus::ready)
            return {NavigationIssue::source, selection};
    }
    if (!work.consume(1))
        return {NavigationIssue::workLimit};
    accepted = {departure.observation,
                proof->executionRevision(),
                departure.connector ? departure.connector->model : nullptr,
                departure.connector ? departure.connector->duration : 0};
    return {};
}
} // namespace rgn
