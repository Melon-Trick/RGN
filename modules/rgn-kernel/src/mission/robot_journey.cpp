// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/mission/robot_trace.h>
#include "detail/setup.h"
#include <array>

namespace rgn {
namespace {
// IDs belong to the private single-action definition. Execution and mission
// lifetimes still come from the host, never from these local identifiers.
constexpr MissionStateId idle{1}, moving{2}, arrived{3}, failed{4}, cancelled{5};
constexpr MissionEventId go{1}, success{2}, error{3}, stoppedEvent{4};
constexpr std::array actions{MissionActionId{1}};
constexpr std::array claims{MissionResourceId{1}};

StateMachineBuild
journeyMission(MissionValue destination, const RobotJourneyLimits& limits, WorkContext& context) {
    // O(1) nodes, claims and transitions independent of route length. Use
    // the same work grant for both definitions and opening the instance.
    MissionActionBuilder plan({1, 1, actions.size(), claims.size(), limits.planBytes}, context);
    auto action = plan.action({actions.front(),
                               static_cast<MissionValueKind>(destination.index()),
                               MissionValueKind::unit,
                               claims})
                      .invoke(actions.front(), destination)
                      .build();
    if (!action.plan)
        return {action.status, {}};
    MissionActionBinding binding{
        std::move(*action.plan), {1, limits.actionBytes}, success, error, stoppedEvent, {}};
    StateMachineBuilder builder(1, {5, 4, 0, 4, 0, limits.machineBytes, 0, 0, 0, 0, 1, 0}, context);
    return builder.initial(idle)
        .state(idle)
        .state(moving)
        .state(arrived, true)
        .state(failed, true)
        .state(cancelled, true)
        .event(go, MissionValueKind::unit)
        .event(success, MissionValueKind::unit)
        .event(error, MissionValueKind::unit)
        .event(stoppedEvent, MissionValueKind::unit)
        .act({idle, go, moving}, binding)
        .transition({moving, success, arrived})
        .transition({moving, error, failed})
        .transition({moving, stoppedEvent, cancelled})
        .build();
}

bool terminal(MissionActionPhase phase) noexcept {
    return phase == MissionActionPhase::succeeded || phase == MissionActionPhase::failed
           || phase == MissionActionPhase::cancelled;
}
}

RobotJourneyOpen RobotBuilder::navigateTo(MissionValue destination,
                                          RobotJourneyLimits limits,
                                          WorkContext& context,
                                          MissionTime start) const noexcept {
    if (mission_ || !navigationActions_.empty() || !profile_ || bool(context_) == bool(regional_)
        || !host_)
        return {DecisionStatus::invalidInput, {}};
    try {
        auto machine = journeyMission(destination, limits, context);
        if (!machine.machine)
            return {machine.status, {}};
        auto builder = *this;
        auto opened = builder.mission(*machine.machine)
                          .navigationActions(actions, claims.front())
                          .open(limits.robot, context, start);
        if (!opened.robot)
            return {opened.status, {}};
        const auto posted = opened.robot->post({go, {}}, context.work);
        if (posted != MissionPostStatus::accepted)
            return {posted == MissionPostStatus::workLimit ? DecisionStatus::workLimit
                                                           : DecisionStatus::invalidInput,
                    {}};
        const auto initial = opened.robot->advance(start, context);
        if (initial.status != DecisionStatus::ready)
            return {initial.status, {}};
        if (initial.state != moving)
            return {DecisionStatus::invalidInput, {}};
        return {DecisionStatus::ready, RobotJourney(std::move(*opened.robot), start)};
    } catch (const QuotaResource::LimitExceeded&) {
        return {DecisionStatus::memoryLimit, {}};
    } catch (const std::bad_alloc&) {
        return {DecisionStatus::allocationFailure, {}};
    } catch (...) {
        return {DecisionStatus::callbackFailure, {}};
    }
}

RobotJourney::RobotJourney(Robot&& robot, MissionTime start) noexcept
    : robot_(std::move(robot)), time_(start) {}

bool RobotJourney::finished() const noexcept {
    return phase_ == RobotJourneyPhase::arrived || phase_ == RobotJourneyPhase::cancelled
           || phase_ == RobotJourneyPhase::failed;
}

RobotJourneyPhase RobotJourney::phase() const noexcept {
    if (pendingMovement())
        return RobotJourneyPhase::reconciling;
    if (cancelling_ && !finished() && phase_ != RobotJourneyPhase::settling)
        return RobotJourneyPhase::stopping;
    return phase_;
}

void RobotJourney::cancel() noexcept {
    if (!finished() && phase_ != RobotJourneyPhase::settling)
        cancelling_ = true;
}

const MovementCommand* RobotJourney::pendingMovement() const noexcept {
    return robot_.pendingMovement();
}

std::optional<RobotNavigationStatus> RobotJourney::navigation() const noexcept {
    return last_ ? last_ : robot_.navigation();
}

std::optional<MovementObservation> RobotJourney::arrival() const noexcept {
    return last_ ? arrival_ : robot_.arrival();
}

std::optional<NavigationStop> RobotJourney::stopped() const noexcept {
    return last_ ? stopped_ : robot_.stopped();
}

RobotMovementUpdate RobotJourney::receiveMovement(const ExecutionReceipt& receipt,
                                                  WorkBudget& work) noexcept {
    if (busy_ || finished())
        return {DecisionStatus::refused, {}};
    busy_ = true;
    mission_detail::LeaveSetup leave{busy_};
    return robot_.receiveMovement(receipt, work);
}

RobotJourneyStep RobotJourney::settle(MissionTime now, WorkContext& context) noexcept {
    phase_ = RobotJourneyPhase::settling;
    const auto result = robot_.advance(now, context);
    if (result.status != DecisionStatus::ready)
        return {result.status, phase_, {}};
    if (result.state == arrived && arrival_)
        phase_ = RobotJourneyPhase::arrived;
    else if (result.state == cancelled)
        phase_ = RobotJourneyPhase::cancelled;
    else {
        phase_ = RobotJourneyPhase::failed;
        if (failure_ == DecisionStatus::ready)
            failure_ = DecisionStatus::refused;
    }
    return {failure_, phase_, {}};
}

RobotJourneyStep RobotJourney::tick(MissionTime now,
                                    const MovementObservation& observation,
                                    double step,
                                    WorkContext& context,
                                    const AvoidancePhaseInput* avoidance) noexcept {
    if (busy_)
        return {DecisionStatus::refused, phase_, {}};
    if (finished())
        return {failure_, phase_, {}};
    if (now < time_)
        return {DecisionStatus::invalidInput, phase(), {}};
    busy_ = true;
    mission_detail::LeaveSetup leave{busy_};
    time_ = now;
    if (phase_ == RobotJourneyPhase::settling)
        return settle(now, context);
    if (pendingMovement())
        return {DecisionStatus::ready,
                RobotJourneyPhase::reconciling,
                {},
                ExecutionEvent::awaitingReceipt};

    // One bounded planning poll OR one proposal. O(1) bookkeeping and retained
    // evidence, no polling loop. The physical owner alone advances the path.
    auto state = robot_.navigation();
    if (state && state->regional)
        problem_ = state->regional->problem;
    const bool retiring = robot_.terminalReceipt() != nullptr;
    if (retiring) {
        // A successful poll may retire the entire attempt. Copy proof first,
        // including on quota exhaustion. Allocation can fail after a ticket
        // was issued but before a physical attempt was constructed.
        if (!state)
            state =
                RobotNavigationStatus{robot_.terminalReceipt()->ticket, {}, {}, {}, false, true};
        arrival_ = robot_.arrival();
        stopped_ = robot_.stopped();
    }
    if (cancelling_ && !stopSent_ && !retiring) {
        const auto status = robot_.cancelAction(context.work);
        if (status != DecisionStatus::ready)
            return {status, phase(), {}};
        stopSent_ = true;
    }
    if (state && state->execution && !state->awaitingMissionReceipt
        && (!cancelling_ || state->stopping)) {
        phase_ = state->stopping                                  ? RobotJourneyPhase::stopping
                 : state->regional && state->regional->restarting ? RobotJourneyPhase::planning
                                                                  : RobotJourneyPhase::moving;
        auto proposed = robot_.proposeMovement(observation, step, context.work, avoidance);
        if (!proposed.proposal)
            return {proposed.status, phase(), {}};
        return {proposed.status,
                phase_,
                std::move(proposed.proposal->command),
                proposed.proposal->update.event};
    }

    const auto poll = robot_.nextAction(context);
    if (poll.navigation.issue != NavigationIssue::none)
        problem_ = poll.navigation;
    if (terminal(poll.phase) && poll.status == DecisionStatus::ready) {
        last_ = std::move(state);
        if (last_) {
            last_->awaitingMissionReceipt = false;
            // The successful terminal poll retired the attempt after the
            // pre-poll snapshot. Preserve cumulative work, clear only live
            // residence. O(1), without touching a released lease or invoking
            // provider destructors inside requestInterruption().
            if (last_->regional)
                last_->regional->residentBytes = 0;
        }
        return settle(now, context);
    }
    if (poll.status != DecisionStatus::ready && !retiring && robot_.terminalReceipt())
        failure_ = poll.status;
    return {poll.status, phase(), {}};
}

RobotJourneyStep RobotJourney::tick(MissionTime now,
                                    const MovementObservation& observation,
                                    double step,
                                    WorkContext& context,
                                    MovementCommandTarget& target,
                                    WorkContext& physical,
                                    const AvoidancePhaseInput* avoidance) noexcept {
    return tickTarget(now, observation, step, context, target, physical, nullptr, {}, avoidance);
}

RobotJourneyStep RobotJourney::tick(MissionTime now,
                                    const MovementObservation& observation,
                                    double step,
                                    WorkContext& context,
                                    MovementCommandTarget& target,
                                    WorkContext& physical,
                                    RobotTraceWriter& writer,
                                    std::span<const std::byte> events,
                                    const AvoidancePhaseInput* avoidance) noexcept {
    return tickTarget(
        now, observation, step, context, target, physical, &writer, events, avoidance);
}

RobotJourneyStep RobotJourney::tickTarget(MissionTime now,
                                          const MovementObservation& observation,
                                          double step,
                                          WorkContext& context,
                                          MovementCommandTarget& target,
                                          WorkContext& physical,
                                          RobotTraceWriter* writer,
                                          std::span<const std::byte> events,
                                          const AvoidancePhaseInput* avoidance) noexcept {
    if (busy_)
        return {DecisionStatus::refused, phase_, {}};
    if (!finished() && (physical.work.exhausted() || context.work.exhausted())) {
        // The target gate has no equivalent input in manual replay.
        if (writer)
            writer->missing();
        return {DecisionStatus::workLimit, phase(), {}};
    }
    // O(1) extra state. Only capture copies the command and O(events.size())
    // bytes into bounded storage. Serialize before submit can change the observation.
    const auto available = writer ? context.work.limit() - context.work.used() : 0;
    auto action = tick(now, observation, step, context, avoidance);
    if (writer)
        writer->tick({now, observation, step, available, events}, action, problem());
    if (action.status != DecisionStatus::ready
        || (!action.command && action.event != ExecutionEvent::awaitingReceipt))
        return action;
    // The effect can precede an exception or an exhausted receipt grant.
    // Keep the original command in the session until it is reconciled. This
    // costs O(1) control state and never retries submit on an uncertain result.
    const auto* pending = pendingMovement();
    if (!pending)
        return {DecisionStatus::invalidInput, phase(), {}};
    busy_ = true;
    mission_detail::LeaveSetup leave{busy_};
    try {
        const auto receipt =
            action.command ? target.submit(*action.command, physical)
                           : target.reconcile(pending->execution(), pending->sequence(), physical);
        const auto remaining = writer ? context.work.limit() - context.work.used() : 0;
        const auto applied = robot_.receiveMovement(receipt, context.work);
        if (writer)
            writer->receipt({receipt, remaining}, applied);
        return {applied.status,
                phase(),
                {},
                applied.update ? applied.update->event : ExecutionEvent::awaitingReceipt};
    } catch (const QuotaResource::LimitExceeded&) {
        return {DecisionStatus::memoryLimit, phase(), {}, ExecutionEvent::awaitingReceipt};
    } catch (const std::bad_alloc&) {
        return {DecisionStatus::allocationFailure, phase(), {}, ExecutionEvent::awaitingReceipt};
    } catch (...) {
        return {DecisionStatus::callbackFailure, phase(), {}, ExecutionEvent::awaitingReceipt};
    }
}
}
