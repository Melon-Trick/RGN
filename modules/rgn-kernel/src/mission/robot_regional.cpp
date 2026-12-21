// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "detail/robot_regional.h"
#include "detail/robot_host.h"
#include "../navigation/detail/frame.h"
#include <cmath>
#include <limits>

namespace rgn::mission_detail {
namespace {
// Preserve the reason before releasing either search. O(1) from the terminal
// report, with no second traversal or retention of the graph or its frontier.
NavigationProblem searchFailure(const SearchReport& report) noexcept {
    switch (report.status) {
        case SearchStatus::noPath:
            if (!report.incompleteCoverage)
                return {NavigationIssue::noPath};
            [[fallthrough]];
        case SearchStatus::missingData:
            return {NavigationIssue::source, SearchSourceStatus::missingData};
        case SearchStatus::workLimit:
            return {NavigationIssue::workLimit};
        case SearchStatus::memoryLimit:
            return {NavigationIssue::memoryLimit};
        case SearchStatus::stale:
            return {NavigationIssue::stale};
        default:
            return {NavigationIssue::search};
    }
}
} // namespace

NavigationProblem regionalHostProblem(DecisionStatus status) noexcept {
    switch (status) {
        case DecisionStatus::workLimit:
            return {NavigationIssue::workLimit};
        case DecisionStatus::memoryLimit:
            return {NavigationIssue::memoryLimit};
        case DecisionStatus::allocationFailure:
            return {NavigationIssue::allocationFailure};
        default:
            return {NavigationIssue::callbackFailure};
    }
}
RobotRegionalSelection::RobotRegionalSelection(RobotStorage& robot,
                                               RegionalRouteTopology& topology,
                                               MovementWorld& world,
                                               SourceRevision revision)
    : repair(topology,
             world,
             robot.body,
             robot.profile->configuration,
             revision,
             {},
             robot.attempt->planning),
      search(topology, robot.profile->configuration.values().maximumPathBytes, *robot.memory) {}

RobotRegionalAttempt::RobotRegionalAttempt(RobotStorage& robot,
                                           const RobotNavigationRequest& request)
    : route(*request.regional), world(request.world), revisions(request.revisions),
      initial(request.observation), goal(request.goal.state) {
    builder.body(robot.body, *world)
        .configuration(robot.profile->configuration)
        .search(*robot.regional);
    start(robot);
}

void RobotRegionalAttempt::start(RobotStorage& robot) {
    // Drop the previous query and its path before allocating the new search.
    // The total byte and work grants are shared across all re-anchors.
    selection.emplace(robot, *route.topology, *world, revisions.request);
    auto& [repair, search] = *selection;
    const auto& settings = robot.profile->configuration.values();
    if (revisions.graph != route.topology->revision() || repair.revision() != revisions.request
        || !revisions.request.identity || !revisions.source.identity
        || !revisions.source.revision) {
        problem = {NavigationIssue::stale};
        return;
    }
    const auto status = search.start(*robot.regional,
                                     settings.strategy,
                                     repair,
                                     route.initial,
                                     robot.attempt->planning,
                                     settings.search);
    if (status != SearchCreationStatus::ready)
        problem = {NavigationIssue::strategy, SearchSourceStatus::ready, status};
}

DecisionStatus RobotRegionalAttempt::fail(NavigationProblem cause) noexcept {
    problem = cause;
    if (problem.issue == NavigationIssue::none)
        problem.issue = NavigationIssue::invalidInput;
    if (problem.issue == NavigationIssue::memoryLimit)
        return DecisionStatus::memoryLimit;
    if (problem.issue == NavigationIssue::workLimit)
        return DecisionStatus::workLimit;
    if (problem.issue == NavigationIssue::allocationFailure)
        return DecisionStatus::allocationFailure;
    if (problem.issue == NavigationIssue::callbackFailure)
        return DecisionStatus::callbackFailure;
    return DecisionStatus::refused;
}

DecisionStatus RobotRegionalAttempt::select(RobotStorage& robot) {
    auto& search = selection->search;
    std::optional<navigation_detail::Frame> frame;
    if (robot.limits.maximumPlanningTimePerPoll) {
        frame.emplace(
            robot.limits.planningFrame(), &robot.attempt->planning, departure.has_value());
        const auto pending = [&] {
            const auto state = search.report();
            return state && state->status == SearchStatus::inProgress;
        };
        robot.attempt->frame = frame->run(*robot.memory, pending, [&] { search.advance(1); });
    } else
        search.advance(robot.limits.planningStepsPerPoll);
    const auto report = search.report();
    if (!report)
        return fail({NavigationIssue::stale});
    switch (report->status) {
        case SearchStatus::inProgress:
            return DecisionStatus::ready;
        case SearchStatus::found:
            break;
        default:
            return fail(searchFailure(*report));
    }
    if (frame && frame->expired()) {
        robot.attempt->frame->stop = NavigationFrameStop::timeLimit;
        return DecisionStatus::ready;
    }
    const auto copied = search.cachePath();
    if (frame)
        robot.attempt->frame = frame->finish(*robot.memory, NavigationFrameStop::settled);
    if (copied == SearchCopyStatus::bufferTooSmall)
        return fail({NavigationIssue::memoryLimit});
    if (copied == SearchCopyStatus::workLimit)
        return fail({NavigationIssue::workLimit});
    const auto path = search.path();
    if (copied != SearchCopyStatus::copied || path.empty() || path.front().state != route.initial
        || path.back().state != route.destination)
        return fail({NavigationIssue::path});
    return DecisionStatus::ready;
}

bool RobotRegionalAttempt::last(std::size_t edge) const noexcept {
    return edge + 2 >= selection->search.path().size();
}

DecisionStatus RobotRegionalAttempt::missing(RobotStorage& robot,
                                             SourceRevision region,
                                             const MovementObservation& observed) {
    refinement.reset();
    if (retries >= route.maximumMissingRetries)
        return fail({NavigationIssue::source, SearchSourceStatus::missingData});
    ++retries;
    // The chord is a lower bound on remaining path length. O(1) time and
    // storage, no scan of the guide. A blocked departure is immediately due.
    const bool moving = authority && authority->report().authority == ExecutionAuthority::owned;
    const auto remaining =
        moving ? (current.terminal.position - observed.state.position).length() : 0.;
    const auto demand = RegionalStreamingHorizon{remaining,
                                                 observed.state.velocity.length(),
                                                 route.guaranteedDeceleration,
                                                 route.responseTime,
                                                 route.preparationTime}
                            .predict();
    if (!demand)
        return fail({NavigationIssue::invalidInput});
    const auto status =
        invokeHost(robot, {robot.attempt->planning, *robot.memory}, [&](WorkContext& work) {
            robot.host->requestRegion({robot.attempt->order.ticket,
                                       robot.body,
                                       world->revision(),
                                       revisions.graph,
                                       region,
                                       *demand},
                                      work);
        });
    if (status != DecisionStatus::ready)
        return fail(regionalHostProblem(status));
    if (selection->repair.revision() != revisions.request)
        return fail({NavigationIssue::stale});
    if (moving && demand->reason == RegionalDemandReason::brakingReserve)
        return fail({NavigationIssue::source, SearchSourceStatus::missingData});
    return DecisionStatus::waitingForObservation;
}

DecisionStatus RobotRegionalAttempt::admit(RobotStorage& robot, SourceRevision revision) {
    auto plan = refinement->takePlan();
    refinement.reset();
    if (!plan || !plan->prepared() || selection->repair.revision() != revisions.request)
        return fail({NavigationIssue::stale});
    const auto& sequence = *plan->prepared();
    const auto& movement = sequence.request();
    const auto edge = authority && !departure ? index + 1 : index;
    if (movement.body.value != robot.body.value
        || ((!authority || departure) && movement.initial != initial.state)
        || (last(edge) && movement.terminal != goal) || (!last(edge) && sequence.phases().empty()))
        return fail({NavigationIssue::invalidInput});
    const Window window{revision, movement.terminal, sequence.phases().size()};
    auto& attempt = *robot.attempt;
    if (!authority || departure) {
        // The departed execution stays in the only slot until its stop has
        // certified this plan. No pending or owned execution is replaceable.
        if (departure) {
            departure.reset();
            authority.reset();
            attempt.issuedMovement = false;
            attempt.ownedMovement = false;
            restarting = false;
        }
        if (!plan->execution(authority, attempt.revision, attempt.execution))
            return fail({NavigationIssue::movement});
        current = window;
    } else {
        SourceRevision token{};
        const auto granted = permit(robot, revision, movement.initial, {}, token);
        if (granted != DecisionStatus::ready)
            return granted;
        const auto status = plan->stageRegional(*authority, token, route.limits.maximumLoadBytes);
        if (status != MovementStatus::ready)
            return fail({NavigationIssue::movement,
                         SearchSourceStatus::ready,
                         SearchCreationStatus::ready,
                         status});
        successor = window;
        staged = true;
    }
    retries = 0;
    return DecisionStatus::ready;
}

DecisionStatus RobotRegionalAttempt::prepare(RobotStorage& robot,
                                             const MovementObservation& observed) {
    auto& [repair, search] = *selection;
    if (repair.revision() != revisions.request)
        return fail({NavigationIssue::stale});
    if (search.path().empty())
        return select(robot);
    if (staged || (authority && !departure && last(index)))
        return DecisionStatus::ready;
    const auto edge = authority && !departure ? index + 1 : index;
    if (edge > std::numeric_limits<std::uint64_t>::max() - revisions.source.revision)
        return fail({NavigationIssue::invalidInput});
    const SourceRevision revision{revisions.source.identity, revisions.source.revision + edge};
    std::optional<navigation_detail::Frame> frame;
    if (robot.limits.maximumPlanningTimePerPoll)
        frame.emplace(
            robot.limits.planningFrame(), &robot.attempt->planning, departure.has_value());
    if (!refinement) {
        auto limits = route.limits;
        const auto resident = authority ? authority->regionalResidentBytes() : 0;
        if (resident > limits.maximumLoadBytes)
            return fail({NavigationIssue::memoryLimit});
        limits.maximumLoadBytes -= resident;
        const auto report = search.report();
        if (!report || report->status != SearchStatus::found)
            return fail({NavigationIssue::stale});
        refinement.emplace(builder.refineRegional(repair,
                                                  *report,
                                                  search.path(),
                                                  edge,
                                                  *route.provider,
                                                  revision,
                                                  limits,
                                                  *robot.memory,
                                                  departure ? &*departure : nullptr));
    }
    // A synchronous provider may consume the slice. Keep the same refinement
    // and its leases until the next poll. No repeated lookup or extra grant.
    if (const auto key = refinement->missingRegion()) {
        if (frame && frame->expired()) {
            robot.attempt->frame = frame->finish(*robot.memory, NavigationFrameStop::timeLimit);
            return DecisionStatus::ready;
        }
        const auto status = missing(robot, *key, observed);
        if (frame)
            robot.attempt->frame = frame->finish(*robot.memory, NavigationFrameStop::settled);
        return status;
    }
    NavigationReport result{};
    if (frame) {
        const auto local = refinement->advanceFrame(frame->remaining());
        result = refinement->report();
        const bool defer = result.phase == NavigationPhase::ready && frame->expired();
        robot.attempt->frame = frame->finish(
            *robot.memory, defer ? NavigationFrameStop::timeLimit : local.stop, &local);
        if (defer)
            return DecisionStatus::ready;
    } else
        result = refinement->advance(robot.limits.planningStepsPerPoll);
    if (result.phase == NavigationPhase::planning)
        return DecisionStatus::ready;
    if (result.phase == NavigationPhase::failed && result.problem.issue == NavigationIssue::search)
        return fail(searchFailure(result.search));
    if (result.phase != NavigationPhase::ready)
        return fail(result.problem);
    return admit(robot, revision);
}

RobotMovementProposal RobotRegionalAttempt::propose(RobotStorage& robot,
                                                    const MovementObservation& observed,
                                                    double step,
                                                    const AvoidancePhaseInput* avoidance) {
    if (!authority)
        return {DecisionStatus::refused, {}};
    if (restarting)
        return {restart(robot, observed), {}};
    const auto report = authority->report();
    if (!authority->pending() && !report.interruptionRequested
        && (report.phase == ExecutionPhase::ready || report.phase == ExecutionPhase::active)) {
        if (observed.body.value != robot.body.value || observed.source != world->revision())
            return {DecisionStatus::waitingForObservation, {}};
        const auto status = prepare(robot, observed);
        if (problem.issue != NavigationIssue::none) {
            authority->requestInterruption();
            if (report.phase == ExecutionPhase::ready)
                return {status, {}};
        } else if (staged && !avoidance && observed.state != current.terminal && std::isfinite(step)
                   && step > 0) {
            if (auto renewed = renew(robot, observed))
                return {DecisionStatus::ready, std::move(renewed)};
        } else if (!staged && !last(index)) {
            if (report.phase == ExecutionPhase::ready)
                return {status, {}};
            // Never issue a local release for an intermediate destination.
            if (report.movementIndex + 1 >= current.phases) {
                fail({NavigationIssue::source, SearchSourceStatus::missingData});
                authority->requestInterruption();
            }
        }
    }
    auto proposal = authority->propose(observed, step, avoidance);
    confirm(proposal.update.event);
    return {DecisionStatus::ready, std::move(proposal)};
}

ExecutionUpdate RobotRegionalAttempt::acknowledge(RobotStorage& robot,
                                                  const ExecutionReceipt& receipt) {
    const auto& pending = authority->pending();
    const bool transfer = pending && pending->kind() == MovementCommandKind::transition
                          && pending->regionalContinuation();
    const auto update = authority->acknowledge(receipt);
    // Only the native receipt transition commits a new prefix. Unknown,
    // foreign or duplicate receipts leave the cursor and leases unchanged.
    if (transfer && update.event == ExecutionEvent::began) {
        ++index;
        ++transfers;
        current = successor;
        staged = false;
    }
    if (update.event == ExecutionEvent::interrupted)
        stopped(robot, update.report);
    confirm(update.event);
    return update;
}

void RobotRegionalAttempt::confirm(ExecutionEvent event) noexcept {
    if (event != ExecutionEvent::completed)
        return;
    // Validate the route epoch at receipt, never again on a read-only poll.
    // A later publication cannot revoke a previously observed arrival.
    confirmedArrival = last(index) && !staged && current.terminal == goal
                       && selection->repair.revision() == revisions.request
                       && authority->arrival().has_value();
    if (!confirmedArrival)
        problem = {NavigationIssue::stale};
}

RobotRegionalProgress RobotRegionalAttempt::progress(const RobotStorage& robot) const noexcept {
    const auto active = authority ? authority->regionalResidentBytes() : 0;
    const auto incoming = refinement ? refinement->regionalResidentBytes() : 0;
    return {problem,
            transfers,
            active + incoming,
            robot.attempt->planning.used(),
            robot.attempt->execution.used(),
            restarts,
            restarting};
}
} // namespace rgn::mission_detail
