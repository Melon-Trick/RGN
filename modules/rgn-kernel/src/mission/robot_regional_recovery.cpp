// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "detail/robot_regional.h"
#include "detail/robot_host.h"
#include "../navigation/detail/stopped_observation.h"
#include "../navigation/detail/frame.h"
#include <cmath>
#include <limits>

namespace rgn::mission_detail {
DecisionStatus RobotRegionalAttempt::permit(RobotStorage& robot,
                                            SourceRevision incoming,
                                            const MovementState& frontier,
                                            std::optional<RobotRegionalRenewal> renewal,
                                            SourceRevision& token) {
    auto& attempt = *robot.attempt;
    const RobotRegionalHandoff handoff{attempt.order.ticket,
                                       attempt.revision,
                                       world->revision(),
                                       revisions.graph,
                                       current.revision,
                                       incoming,
                                       frontier,
                                       robot.body.value,
                                       renewal};
    RobotRegionalPermit permit{};
    bool granted = false;
    const auto checked =
        invokeHost(robot, {attempt.planning, *robot.memory}, [&](WorkContext& work) {
            granted = robot.host->permitRegional(handoff, permit, work);
        });
    if (checked != DecisionStatus::ready)
        return fail(regionalHostProblem(checked));
    if (!granted || permit.handoff != handoff || !permit.identity.identity
        || !permit.identity.revision || (renewal && permit.identity == renewal->previous)
        || selection->repair.revision() != revisions.request)
        return fail({NavigationIssue::stale});
    token = permit.identity;
    return DecisionStatus::ready;
}

std::optional<ExecutionProposal> RobotRegionalAttempt::renew(RobotStorage& robot,
                                                             const MovementObservation& observed) {
    const auto& policy = robot.profile->configuration.values().execution.recovery;
    const auto boundary = authority->regionalFrontier();
    // O(1) screening and one permission, no new query, window or guide.
    // The existing execution revalidates the first incoming phase including
    // body, clock, contacts, observation ordering and model revision.
    if (!policy || !policy->rejoin || !boundary || observed.owner != robot.attempt->revision
        || !std::isfinite(observed.time) || observed.state.support != current.terminal.support
        || observed.state.hostState != current.terminal.hostState
        || !policy->rejoin->contains(observed.state, current.terminal))
        return {};
    const RobotRegionalRenewal renewal{boundary->permit, observed.version, observed.time};
    SourceRevision token{};
    if (permit(robot, successor.revision, observed.state, renewal, token)
        != DecisionStatus::ready) {
        authority->requestInterruption();
        return {};
    }
    return authority->proposeRegionalContinuation(observed, token);
}

void RobotRegionalAttempt::stopped(RobotStorage& robot, const ExecutionReport& report) noexcept {
    // MovementExecution has retired its leases. A partially prepared future
    // window also has no remaining consumer, even when no restart is allowed.
    refinement.reset();
    staged = false;
    const auto& policy = robot.profile->configuration.values().execution.recovery;
    if (robot.attempt->stopping || !policy || restarts >= route.maximumRestarts
        || !authority->stopped())
        return;
    if (report.recovery)
        restarting = report.recovery->stopObserved
                     && report.recovery->action == RecoveryAction::stopThenReplan;
    else if (problem.issue == NavigationIssue::stale
             && selection->repair.revision() != revisions.request)
        restarting = policy->afterStaleInput == RecoveryContinuation::replan;
}

DecisionStatus RobotRegionalAttempt::restart(RobotStorage& robot,
                                             const MovementObservation& observed) {
    // Clear the latch first. Refusal, an exception or an exhausted grant must
    // never turn a failed restart callback into an implicit second attempt.
    restarting = false;
    const auto proof = authority->stopped();
    if (!proof || robot.attempt->stopping || observed.source != world->revision()
        || !navigation_detail::confirmsStoppedDeparture(*proof, observed, true))
        return fail({NavigationIssue::stale});
    if (!departure) {
        std::optional<navigation_detail::Frame> frame;
        if (robot.limits.maximumPlanningTimePerPoll)
            frame.emplace(robot.limits.planningFrame(), &robot.attempt->planning, true);
        constexpr auto max = std::numeric_limits<std::uint64_t>::max();
        if (robot.executionSequence == max || revisions.request.revision == max
            || current.revision.revision > max - 2)
            return fail({NavigationIssue::invalidInput});
        // Reserve both old slots, including an unpublished successor. The
        // host must confirm that the original goal still maps to this graph.
        const auto topology = route.topology->revision();
        if (topology.identity != revisions.graph.identity
            || topology.revision < revisions.graph.revision)
            return fail({NavigationIssue::stale});
        const RobotRegionalRestartKey key{
            robot.attempt->order.ticket,
            authority->executionRevision(),
            observed.source,
            topology,
            {current.revision.identity, current.revision.revision + 2},
            route.destination,
            observed.version};
        RobotRegionalRestart reply{};
        bool granted = false;
        const auto checked =
            invokeHost(robot, {robot.attempt->planning, *robot.memory}, [&](WorkContext& work) {
                granted = robot.host->restartRegional(key, observed, reply, work);
            });
        if (checked != DecisionStatus::ready)
            return fail(regionalHostProblem(checked));
        if (!granted || reply.key != key || !reply.executionIdentity
            || reply.executionIdentity == key.previous.identity || world->revision() != key.world
            || route.topology->revision() != key.topology
            || !navigation_detail::confirmsStoppedDeparture(
                *proof, observed, reply.connector.has_value()))
            return fail({NavigationIssue::stale});
        ++restarts;
        route.initial = reply.anchor;
        initial = observed;
        revisions.source = key.firstWindow;
        revisions.graph = key.topology;
        ++revisions.request.revision;
        index = 0;
        retries = 0;
        problem = {};
        departure.emplace(RegionalStoppedDeparture{
            *authority, observed, route.initial, route.destination, std::move(reply.connector)});
        robot.attempt->revision = {reply.executionIdentity, ++robot.executionSequence};
        start(robot);
        if (frame)
            robot.attempt->frame = frame->finish(*robot.memory, NavigationFrameStop::settled);
        if (problem.issue != NavigationIssue::none)
            return DecisionStatus::refused;
        if (frame) {
            // As for the initial open, start searching on the next poll.
            restarting = true;
            return DecisionStatus::ready;
        }
    } else if (!navigation_detail::confirmsStoppedState(initial, observed)) {
        return fail({NavigationIssue::stale});
    }
    const auto status = prepare(robot, observed);
    restarting = departure.has_value() && problem.issue == NavigationIssue::none;
    return status;
}
} // namespace rgn::mission_detail
