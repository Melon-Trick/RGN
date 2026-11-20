// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "detail/robot_storage.h"
#include "detail/setup.h"
#include <limits>

namespace rgn::mission_detail {
namespace {
void record(RobotStorage& robot,
            MissionActionTicket ticket,
            MissionActionReceiptKind kind) noexcept {
    robot.receipt = DeferredRobotReceipt{{ticket,
                                          kind,
                                          kind == MissionActionReceiptKind::succeeded
                                              ? std::optional{MissionValue{}}
                                              : std::nullopt},
                                         kind != MissionActionReceiptKind::accepted};
}

void record(RobotStorage& robot, MissionActionReceiptKind kind) noexcept {
    record(robot, robot.attempt->order.ticket, kind);
}

bool waitsForInput(DecisionStatus status) noexcept {
    return status == DecisionStatus::waitingForObservation || status == DecisionStatus::workLimit
           || status == DecisionStatus::memoryLimit;
}

template <class Read>
auto readHost(RobotStorage& robot, WorkContext& upstream, Read read) noexcept
    -> decltype(read(upstream)) {
    QuotaResource memory(robot.limits.maximumHostScratchBytes, upstream.memory);
    WorkContext context{upstream.work, memory};
    try {
        auto input = read(context);
        if (context.work.exhausted())
            return {DecisionStatus::workLimit, {}};
        if (memory.exhausted())
            return {DecisionStatus::memoryLimit, {}};
        if (memory.allocationFailed())
            return {DecisionStatus::allocationFailure, {}};
        return input;
    } catch (const QuotaResource::LimitExceeded&) {
        return {DecisionStatus::memoryLimit, {}};
    } catch (const std::bad_alloc&) {
        return {DecisionStatus::allocationFailure, {}};
    } catch (...) {
        return {DecisionStatus::callbackFailure, {}};
    }
}

RobotNavigationInput resolve(RobotStorage& robot, WorkContext& context) noexcept {
    auto input = readHost(robot, context, [&](WorkContext& work) {
        return robot.host->resolveNavigation(robot.attempt->order, robot.body, work);
    });
    if (input.status != DecisionStatus::ready)
        return {input.request ? DecisionStatus::invalidInput : input.status, {}};
    if (!input.request || !input.request->world || !input.request->snapshot
        || !input.request->executionIdentity
        || input.request->observation.body.value != robot.body.value
        || input.request->observation.owner)
        return {DecisionStatus::invalidInput, {}};
    if (input.request->observation.source != input.request->world->revision())
        return {DecisionStatus::waitingForObservation, {}};
    return input;
}

void openSession(RobotStorage& robot, WorkContext& context, RobotActionPoll& poll) {
    auto input = resolve(robot, context);
    if (input.status != DecisionStatus::ready) {
        poll.status = input.status;
        if (!waitsForInput(input.status))
            record(robot, MissionActionReceiptKind::rejected);
        return;
    }
    auto& attempt = *robot.attempt;
    auto& value = *input.request;
    attempt.revision.identity = value.executionIdentity;
    auto request = robot.context->agent(robot.body);
    request.usingProfile(*robot.profile)
        .in(std::move(value.world))
        .planning(std::move(value.snapshot));
    if (value.initial.domain)
        request.from(*value.initial.domain, value.initial.state);
    else
        request.from(value.initial.state);
    if (value.goal.domain)
        request.goal(*value.goal.domain, value.goal.state);
    else
        request.goal(value.goal.state);
    if (value.stopped)
        request.afterStop(
            value.stopped->proof, value.observation, std::move(value.stopped->connector));
    auto opened = request.openSession(value.revisions, attempt.planning, *robot.memory);
    poll.navigation = opened.problem;
    if (!opened.session || opened.problem.issue != NavigationIssue::none) {
        record(robot, MissionActionReceiptKind::rejected);
        return;
    }
    attempt.session = std::move(opened.session);
    record(robot, MissionActionReceiptKind::accepted);
}

void planOrAdmit(RobotStorage& robot, WorkContext& context, RobotActionPoll& poll) {
    auto& attempt = *robot.attempt;
    auto& session = *attempt.session;
    const auto report = session.report();
    poll.navigation = report.problem;
    if (report.phase == NavigationSessionPhase::planning) {
        const auto next = session.advance(robot.limits.planningStepsPerPoll);
        poll.navigation = next.problem;
        if (next.phase != NavigationSessionPhase::planning
            && next.phase != NavigationSessionPhase::ready)
            record(robot, MissionActionReceiptKind::failed);
        return;
    }
    if (report.phase != NavigationSessionPhase::ready || !session.prepared()) {
        record(robot, MissionActionReceiptKind::failed);
        return;
    }
    auto following = readHost(robot, context, [&](WorkContext& work) {
        return robot.host->resolveFollowing(attempt.order, *session.prepared(), work);
    });
    if (following.status != DecisionStatus::ready) {
        poll.status = following.input ? DecisionStatus::invalidInput : following.status;
        if (!waitsForInput(poll.status))
            record(robot, MissionActionReceiptKind::failed);
        return;
    }
    const auto admission =
        following.input
            ? session.follow(attempt.revision, std::move(*following.input), attempt.execution)
            : session.admit(attempt.revision, attempt.execution);
    poll.navigation = admission.problem;
    if (admission.status == NavigationAdmissionStatus::ready && admission.committed)
        return;
    if (!admission.committed) {
        record(robot, MissionActionReceiptKind::failed);
        return;
    }
    // A post-commit refusal still created the native owner. Drive its
    // interruption through the same authority and retain its grants.
    static_cast<void>(session.requestInterruption());
    settleNavigation(robot);
}
}

void beginNavigation(RobotStorage& robot,
                     MissionActionOrder order,
                     RobotActionPoll& poll) noexcept {
    if (robot.attempt || robot.executionSequence == std::numeric_limits<std::uint64_t>::max()) {
        record(robot, order.ticket, MissionActionReceiptKind::rejected);
        poll.status = DecisionStatus::refused;
        return;
    }
    try {
        robot.attempt = std::allocate_shared<RobotNavigationAttempt>(
            std::pmr::polymorphic_allocator<RobotNavigationAttempt>(robot.memory),
            order,
            SourceRevision{0, robot.executionSequence + 1},
            robot.limits);
        ++robot.executionSequence;
    } catch (const QuotaResource::LimitExceeded&) {
        poll.status = DecisionStatus::memoryLimit;
    } catch (const std::bad_alloc&) {
        poll.status = DecisionStatus::allocationFailure;
    } catch (...) {
        poll.status = DecisionStatus::callbackFailure;
    }
    if (!robot.attempt)
        record(robot, order.ticket, MissionActionReceiptKind::rejected);
}

void stopNavigation(RobotStorage& robot) noexcept {
    auto& attempt = *robot.attempt;
    attempt.stopping = true;
    if (!attempt.session || !attempt.session->execution()) {
        if (attempt.session)
            attempt.session->cancel();
        record(robot, MissionActionReceiptKind::cancelled);
        return;
    }
    static_cast<void>(attempt.session->requestInterruption());
    settleNavigation(robot);
}

void settleNavigation(RobotStorage& robot) noexcept {
    if (!robot.attempt || !robot.attempt->session || robot.receipt)
        return;
    const auto& attempt = *robot.attempt;
    const auto& session = *attempt.session;
    const auto report = session.execution();
    if (!report || report->authority != ExecutionAuthority::notOwned || session.pending())
        return;
    if (session.arrival()) {
        record(robot, MissionActionReceiptKind::succeeded);
    } else if (session.stopped()) {
        record(robot,
               attempt.stopping ? MissionActionReceiptKind::cancelled
                                : MissionActionReceiptKind::failed);
    } else if (report->phase == ExecutionPhase::interrupted && !attempt.issuedMovement) {
        record(robot,
               attempt.stopping ? MissionActionReceiptKind::cancelled
                                : MissionActionReceiptKind::failed);
    } else if ((!attempt.stopping || !attempt.ownedMovement)
               && (report->phase == ExecutionPhase::failed
                   || report->phase == ExecutionPhase::completed)) {
        record(robot, MissionActionReceiptKind::failed);
    }
}

DecisionStatus flushRobotReceipt(RobotStorage& robot, WorkBudget& work) noexcept {
    const auto& pending = *robot.receipt;
    const auto status = robot.mission->receiveAction(pending.receipt, work);
    if (status == DecisionStatus::ready) {
        if (pending.terminal && robot.attempt
            && robot.attempt->order.ticket == pending.receipt.ticket)
            robot.attempt.reset();
        robot.receipt.reset();
    }
    return status;
}

void advanceNavigation(RobotStorage& robot, WorkContext& context, RobotActionPoll& poll) noexcept {
    auto& attempt = *robot.attempt;
    try {
        if (!attempt.session)
            openSession(robot, context, poll);
        else if (!attempt.session->execution())
            planOrAdmit(robot, context, poll);
        else
            settleNavigation(robot);
        return;
    } catch (const QuotaResource::LimitExceeded&) {
        poll.status = DecisionStatus::memoryLimit;
    } catch (const std::bad_alloc&) {
        poll.status = DecisionStatus::allocationFailure;
    } catch (...) {
        poll.status = DecisionStatus::callbackFailure;
    }
    if (robot.receipt)
        return;
    if (!attempt.session) {
        record(robot, MissionActionReceiptKind::rejected);
    } else if (!attempt.session->execution()) {
        record(robot, MissionActionReceiptKind::failed);
    } else {
        static_cast<void>(attempt.session->requestInterruption());
        settleNavigation(robot);
    }
}
}
