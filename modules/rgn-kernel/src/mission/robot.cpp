// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "detail/robot_storage.h"
#include "detail/setup.h"

namespace rgn {
using namespace mission_detail;

Robot::Robot(std::shared_ptr<RobotStorage> data) noexcept : data_(std::move(data)) {}

MissionStateId Robot::state() const noexcept {
    return data_->mission->state();
}

MissionPostStatus Robot::post(MissionEvent event, WorkBudget& work) noexcept {
    return data_->busy ? MissionPostStatus::busy : data_->mission->post(event, work);
}

MissionFactReading Robot::fact(MissionFactId fact, WorkBudget& work) const noexcept {
    return data_->mission->fact(fact, work);
}

DecisionStatus Robot::setFact(MissionFactWrite write, WorkBudget& work) noexcept {
    return data_->busy ? DecisionStatus::refused : data_->mission->setFact(write, work);
}

MissionStep Robot::advance(MissionTime time, WorkContext& context) noexcept {
    if (data_->busy)
        return {MissionOutcome::blocked, DecisionStatus::refused, state(), {}, {}, {}};
    data_->busy = true;
    LeaveSetup leave{data_->busy};
    return data_->mission->advance(time, *data_->host, context);
}

RobotActionPoll Robot::nextAction(WorkContext& context) noexcept {
    auto& robot = *data_;
    const auto phase = robot.mission->actionPhase();
    RobotActionPoll poll{DecisionStatus::ready, phase, MissionActionWait::none, {}, {}};
    if (robot.busy) {
        poll.status = DecisionStatus::refused;
        return poll;
    }
    if (!context.work.consume(1)) {
        poll.status = DecisionStatus::workLimit;
        return poll;
    }
    robot.busy = true;
    LeaveSetup leave{robot.busy};
    if (robot.receipt) {
        poll.status = flushRobotReceipt(robot, context.work);
        poll.phase = robot.mission->actionPhase();
        return poll;
    }
    if (robot.attempt && !robot.attempt->session && phase != MissionActionPhase::stopping) {
        advanceNavigation(robot, context, poll);
        return poll;
    }
    // Reserve O(log A) classification for A registered actions before an
    // irreversible logical publication. An exhausted poll keeps the order.
    if (!robot.actions.empty() && !context.work.consume(std::bit_width(robot.actions.size()) + 1)) {
        poll.status = DecisionStatus::workLimit;
        return poll;
    }
    const auto selected = robot.mission->nextAction(context.work);
    poll.status = selected.status;
    poll.phase = selected.phase;
    poll.wait = selected.wait;
    if (selected.status != DecisionStatus::ready)
        return poll;
    if (selected.order) {
        const auto& order = *selected.order;
        if (!navigationAction(robot, order.action))
            poll.order = order;
        else if (order.command == MissionActionCommand::start)
            beginNavigation(robot, order, poll);
        else if (robot.attempt && robot.attempt->order.ticket == order.ticket)
            stopNavigation(robot);
        else
            poll.status = DecisionStatus::invalidInput;
        return poll;
    }
    if (robot.attempt && phase != MissionActionPhase::stopping)
        advanceNavigation(robot, context, poll);
    return poll;
}

DecisionStatus Robot::receiveAction(const MissionActionReceipt& receipt,
                                    WorkBudget& work) noexcept {
    if (data_->busy)
        return DecisionStatus::refused;
    if ((data_->attempt && data_->attempt->order.ticket == receipt.ticket)
        || (data_->receipt && data_->receipt->receipt.ticket == receipt.ticket))
        return DecisionStatus::invalidInput;
    return data_->mission->receiveAction(receipt, work);
}

DecisionStatus Robot::cancelAction(WorkBudget& work) noexcept {
    return data_->busy ? DecisionStatus::refused : data_->mission->cancelAction(work);
}

DecisionStatus Robot::resumeAction(WorkBudget& work) noexcept {
    return data_->busy ? DecisionStatus::refused : data_->mission->resumeAction(work);
}

bool Robot::hasOutstandingAction() const noexcept {
    return data_->mission->hasOutstandingAction();
}

const MissionActionReceipt* Robot::terminalReceipt() const noexcept {
    return !data_->busy && data_->receipt && data_->receipt->terminal ? &data_->receipt->receipt
                                                                      : nullptr;
}

std::optional<RobotNavigationStatus> Robot::navigation() const noexcept {
    if (data_->busy || !data_->attempt)
        return {};
    const auto& attempt = *data_->attempt;
    return RobotNavigationStatus{
        attempt.order.ticket,
        attempt.session ? std::optional{attempt.session->report()} : std::nullopt,
        attempt.session ? attempt.session->execution() : std::nullopt,
        attempt.session ? std::optional{attempt.session->configuration().provenance().effective}
                        : std::nullopt,
        attempt.stopping,
        data_->receipt && data_->receipt->receipt.ticket == attempt.order.ticket};
}

const MovementCommand* Robot::pendingMovement() const noexcept {
    return !data_->busy && data_->attempt && data_->attempt->session
               ? data_->attempt->session->pending()
               : nullptr;
}

std::optional<MovementObservation> Robot::arrival() const noexcept {
    return !data_->busy && data_->attempt && data_->attempt->session
               ? data_->attempt->session->arrival()
               : std::nullopt;
}

std::optional<NavigationStop> Robot::stopped() const noexcept {
    return !data_->busy && data_->attempt && data_->attempt->session
               ? data_->attempt->session->stopped()
               : std::nullopt;
}

RobotMovementProposal Robot::proposeMovement(const MovementObservation& observation,
                                             double step,
                                             WorkBudget& work,
                                             const AvoidancePhaseInput* avoidance) noexcept {
    auto& robot = *data_;
    if (robot.busy || !robot.attempt || !robot.attempt->session || robot.receipt
        || (robot.mission->actionPhase() == MissionActionPhase::stopping
            && !robot.attempt->stopping))
        return {DecisionStatus::refused, {}};
    if (!work.consume(1))
        return {DecisionStatus::workLimit, {}};
    robot.busy = true;
    LeaveSetup leave{robot.busy};
    try {
        auto proposal = robot.attempt->session->propose(observation, step, avoidance);
        if (proposal && proposal->command)
            robot.attempt->issuedMovement = true;
        settleNavigation(robot);
        return {DecisionStatus::ready, std::move(proposal)};
    } catch (const QuotaResource::LimitExceeded&) {
        return {DecisionStatus::memoryLimit, {}};
    } catch (const std::bad_alloc&) {
        return {DecisionStatus::allocationFailure, {}};
    } catch (...) {
        return {DecisionStatus::callbackFailure, {}};
    }
}

RobotMovementUpdate Robot::receiveMovement(const ExecutionReceipt& receipt,
                                           WorkBudget& work) noexcept {
    auto& robot = *data_;
    if (robot.busy || !robot.attempt || !robot.attempt->session)
        return {DecisionStatus::refused, {}};
    if (!work.consume(1))
        return {DecisionStatus::workLimit, {}};
    robot.busy = true;
    LeaveSetup leave{robot.busy};
    try {
        auto update = robot.attempt->session->acknowledge(receipt);
        if (update && update->report.authority == ExecutionAuthority::owned)
            robot.attempt->ownedMovement = true;
        settleNavigation(robot);
        return {update && update->event != ExecutionEvent::ignored ? DecisionStatus::ready
                                                                   : DecisionStatus::invalidInput,
                std::move(update)};
    } catch (const QuotaResource::LimitExceeded&) {
        return {DecisionStatus::memoryLimit, {}};
    } catch (const std::bad_alloc&) {
        return {DecisionStatus::allocationFailure, {}};
    } catch (...) {
        return {DecisionStatus::callbackFailure, {}};
    }
}
}
