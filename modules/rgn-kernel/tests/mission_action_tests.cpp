// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/mission/action.h>
#include <rgn/mission/submachine.h>
#include <array>
#include <cstdio>
#include <stdexcept>
#include <string_view>

namespace {
using namespace rgn;
using enum DecisionStatus;
using enum MissionActionReceiptKind;

constexpr MissionActionId survey{1}, move{2}, sample{3};
constexpr MissionResourceId sensor{10}, locomotion{11};
constexpr auto integer = MissionValueKind::integer;
constexpr auto unit = MissionValueKind::unit;
constexpr MissionActionPlanLimits planLimits{64, 8, 8, 16, 32768};
constexpr MissionActionRunLimits runLimits{3, 4096};
constexpr MissionActionScope scope{60, 1};
constexpr auto resultValue = MissionValue{std::int64_t{9}};
constexpr MissionStateId idleState{10}, working{11}, finalState{12};
constexpr MissionEventId launchEvent{2}, exitEvent{3}, successEvent{4}, errorEvent{5}, stopEvent{6};
constexpr MissionFactId outputFact{7};
constexpr StateMachineLimits machineLimits{16, 16, 16, 16, 16, 65536, 2, 4, 4, 8, 4, 8};
constexpr MissionInstanceLimits missionLimits{1, 8192, 4096, 4, 2};

void require(bool passed, const char* message) {
    if (!passed)
        throw std::runtime_error(message);
}

struct Environment {
    WorkBudget work{65536};
    std::pmr::memory_resource& memory = *std::pmr::new_delete_resource();
    WorkContext context{work, memory};
    std::array<MissionResourceId, 1> sensorClaim{sensor}, moveClaim{locomotion};
    std::array<MissionResourceId, 2> combined{sensor, locomotion};

    MissionActionBuilder builder() {
        return MissionActionBuilder(planLimits, context);
    }

    MissionActionPlan single(bool resumable = true) {
        return builder()
            .action({survey, unit, integer, sensorClaim, resumable})
            .invoke(survey)
            .build()
            .plan.value();
    }

    MissionActionRun open(const MissionActionPlan& plan,
                          MissionActionRunLimits limits = runLimits,
                          MissionActionScope owner = scope) {
        return plan.open(owner, limits, context).run.value();
    }

    MissionActionOrder order(MissionActionRun& run,
                             MissionActionCommand command = MissionActionCommand::start) {
        const auto next = run.next(work);
        require(next.status == ready && next.order && next.order->command == command,
                "expected published action order");
        return *next.order;
    }

    void receive(MissionActionRun& run,
                 MissionActionTicket ticket,
                 MissionActionReceiptKind kind,
                 std::optional<MissionValue> value = {}) {
        require(run.receive({ticket, kind, value}, work) == ready, "expected valid action receipt");
    }

    void finish(MissionActionRun& run, MissionActionTicket ticket, MissionValue value = {}) {
        receive(run, ticket, accepted);
        receive(run, ticket, succeeded, value);
    }
};

struct Observation final : MissionObservation {
    ConditionReading read(PredicateId, const MissionObservationView&, WorkContext&) override {
        return {ready, ConditionTruth::trueValue};
    }
};

StateMachine
actionMachine(Environment& env, const MissionActionBinding& binding, bool finishAfterSuccess) {
    return StateMachineBuilder(11, machineLimits, env.context)
        .initial(idleState)
        .state(idleState)
        .state(working)
        .state(finalState, true)
        .event(launchEvent, unit)
        .event(exitEvent, unit)
        .event(successEvent, unit)
        .event(errorEvent, unit)
        .event(stopEvent, unit)
        .fact(outputFact, integer)
        .act({idleState, launchEvent, working}, binding)
        .transition({working,
                     successEvent,
                     finishAfterSuccess ? finalState : idleState,
                     0,
                     MissionValueMatch{outputFact, resultValue}})
        .transition({working, exitEvent, finalState})
        .transition({working, stopEvent, working})
        .build()
        .machine.value();
}

void schemas() {
    Environment env;
    require(env.builder().invoke(survey).build().status == invalidInput,
            "every invocation resolves to a declared action");
    require(env.builder().sequence().end().build().status == invalidInput,
            "an empty composition is invalid");
    require(env.builder()
                    .action({survey, unit, unit, {}})
                    .action({survey, unit, unit, {}})
                    .invoke(survey)
                    .build()
                    .status
                == invalidInput,
            "duplicate action identity is rejected");
    const std::array duplicate{sensor, sensor};
    require(env.builder().action({survey, unit, unit, duplicate}).invoke(survey).build().status
                == invalidInput,
            "duplicate claims in one schema are rejected");
    require(env.builder().action({survey, integer, unit, {}}).invoke(survey, true).build().status
                == invalidInput,
            "inputs must match the schema exactly");
    const auto plan = env.builder()
                          .action({survey, integer, integer, env.sensorClaim})
                          .invoke(survey, resultValue)
                          .build()
                          .plan.value();
    auto run = env.open(plan);
    const auto action = env.order(run);
    require(action.action == survey && action.input == resultValue && action.ticket.scope == scope
                && run.receive({action.ticket, succeeded, resultValue}, env.work) == invalidInput,
            "owned input and scope survive publication; success requires acceptance");
    env.receive(run, action.ticket, accepted);
    require(run.receive({action.ticket, succeeded, MissionValue{true}}, env.work) == invalidInput
                && run.receive({action.ticket, failed, resultValue}, env.work) == invalidInput
                && run.phase() == MissionActionPhase::running && run.statistics().active == 1,
            "bad receipt shapes preserve the active attempt");
    env.receive(run, action.ticket, succeeded, resultValue);
    require(run.phase() == MissionActionPhase::succeeded
                && run.result(action.ticket.invocation) == resultValue,
            "success commits the declared typed output");
    const std::array outputs{MissionActionOutput{0, outputFact}};
    const MissionActionBinding incompatible{
        plan, runLimits, successEvent, errorEvent, stopEvent, outputs};
    require(StateMachineBuilder(11, machineLimits, env.context)
                    .initial(idleState)
                    .state(idleState)
                    .state(working)
                    .event(launchEvent, unit)
                    .event(successEvent, unit)
                    .event(errorEvent, unit)
                    .event(stopEvent, unit)
                    .fact(outputFact, MissionValueKind::boolean)
                    .act({idleState, launchEvent, working}, incompatible)
                    .build()
                    .status
                == invalidInput,
            "the mission output binding must match the declared result kind");
}

void cancellation() {
    Environment env;
    const auto plan = env.single();
    auto run = env.open(plan);
    auto other = env.open(plan, runLimits, {scope.owner, scope.generation + 1});
    const auto attempt = env.order(run);
    const auto otherAttempt = env.order(other);
    require(run.receive({otherAttempt.ticket, rejected, {}}, env.work) == invalidInput,
            "external receipts from another run are refused");
    require(run.cancel(env.work) == ready && run.phase() == MissionActionPhase::stopping,
            "requesting cancellation keeps the unacknowledged start alive");
    require(run.receive({attempt.ticket, cancelled, {}}, env.work) == invalidInput,
            "cancellation receipt requires an issued stop");
    const auto stop = env.order(run, MissionActionCommand::stop);
    require(stop.ticket == attempt.ticket && run.statistics().active == 1,
            "the stop targets the exact attempt without releasing claims");
    env.receive(run, attempt.ticket, accepted);
    const auto pending = run.next(env.work);
    require(!pending.order && pending.wait == MissionActionWait::receipt
                && run.resume(env.work) == refused,
            "late start acceptance leaves the run stopping");
    env.receive(run, attempt.ticket, cancelled);
    require(run.phase() == MissionActionPhase::cancelled && run.statistics().active == 0
                && run.receive({attempt.ticket, cancelled, {}}, env.work) == invalidInput,
            "only one valid terminal receipt releases claims");
    require(run.resume(env.work) == ready, "confirmed cancellation permits configured resumption");
    const auto resumed = env.order(run);
    require(resumed.ticket.attempt > attempt.ticket.attempt
                && run.receive({attempt.ticket, accepted, {}}, env.work) == invalidInput,
            "old receipts cannot affect a resumed attempt");
    env.finish(run, resumed.ticket, resultValue);
    require(run.phase() == MissionActionPhase::succeeded && other.statistics().active == 1,
            "actions and leases are isolated across runs");
}

void sequence() {
    Environment env;
    const auto plan = env.builder()
                          .action({survey, unit, integer, env.sensorClaim, true})
                          .action({move, unit, unit, env.moveClaim, true})
                          .action({sample, unit, unit, {}})
                          .sequence()
                          .invoke(survey)
                          .parallel()
                          .invoke(move)
                          .invoke(survey)
                          .end()
                          .invoke(sample)
                          .end()
                          .build()
                          .plan.value();
    auto run = env.open(plan);
    const auto first = env.order(run);
    require(first.action == survey && run.next(env.work).wait == MissionActionWait::receipt,
            "a sequence admits only its current child");
    env.finish(run, first.ticket, resultValue);
    const auto moving = env.order(run);
    const auto concurrent = env.order(run);
    require(moving.action == move && concurrent.action == survey
                && run.next(env.work).wait == MissionActionWait::receipt,
            "a parallel child opens both ready branches before the next sequence child");
    env.finish(run, concurrent.ticket, resultValue);
    require(run.cancel(env.work) == ready, "cancel the incomplete parallel branch");
    require(env.order(run, MissionActionCommand::stop).ticket == moving.ticket,
            "only the live branch receives a stop");
    env.receive(run, moving.ticket, cancelled);
    require(run.resume(env.work) == ready && run.statistics().succeeded == 2
                && run.result(first.ticket.invocation) == resultValue,
            "resumption preserves completed leaves and typed results");
    const auto restarted = env.order(run);
    require(restarted.action == move && restarted.ticket.invocation == moving.ticket.invocation
                && restarted.ticket.attempt > concurrent.ticket.attempt,
            "only the interrupted invocation receives a new attempt");
    env.finish(run, restarted.ticket);
    const auto last = env.order(run);
    require(last.action == sample, "sequence advances after both parallel children succeed");
    env.finish(run, last.ticket);
    require(run.phase() == MissionActionPhase::succeeded, "all composed invocations are complete");

    auto protectedRun = env.open(env.single(false), runLimits, {61, 1});
    const auto protectedOrder = env.order(protectedRun);
    require(protectedRun.cancel(env.work) == ready, "start cancellation for non-resumable action");
    static_cast<void>(env.order(protectedRun, MissionActionCommand::stop));
    env.receive(protectedRun, protectedOrder.ticket, cancelled);
    require(protectedRun.resume(env.work) == refused, "non-resumable action remains cancelled");
}

void parallel() {
    Environment env;
    const auto plan = env.builder()
                          .action({survey, unit, unit, env.sensorClaim})
                          .action({move, unit, unit, env.combined})
                          .action({sample, unit, unit, env.moveClaim})
                          .parallel()
                          .invoke(survey)
                          .invoke(move)
                          .invoke(sample)
                          .end()
                          .build()
                          .plan.value();
    auto run = env.open(plan);
    const auto first = env.order(run);
    const auto disjoint = env.order(run);
    require(first.action == survey && disjoint.action == sample
                && run.next(env.work).wait == MissionActionWait::resource,
            "a blocked multi-resource action keeps no partial claims");
    WorkBudget repeatWait(1);
    const auto cached = run.next(repeatWait);
    require(cached.status == ready && cached.wait == MissionActionWait::resource,
            "repeated polling of a stable conflict costs only one credit");
    env.finish(run, disjoint.ticket);
    require(run.next(env.work).wait == MissionActionWait::resource,
            "out-of-order completion leaves an earlier pending branch reachable");
    env.finish(run, first.ticket);
    const auto combined = env.order(run);
    require(combined.action == move, "both resources must be available before publication");
    env.receive(run, combined.ticket, rejected);
    require(run.phase() == MissionActionPhase::failed,
            "rejected final branch fails the composition");

    auto failure = env.open(plan, runLimits, {62, 1});
    const auto failed = env.order(failure);
    const auto survivor = env.order(failure);
    env.receive(failure, failed.ticket, accepted);
    env.receive(failure, failed.ticket, MissionActionReceiptKind::failed);
    require(failure.phase() == MissionActionPhase::stopping
                && env.order(failure, MissionActionCommand::stop).ticket == survivor.ticket
                && !failure.next(env.work).order,
            "branch failure stops siblings and suppresses pending starts");
    env.receive(failure, survivor.ticket, cancelled);
    require(failure.phase() == MissionActionPhase::failed && failure.statistics().active == 0,
            "end of the group waits for the last confirmed receipt");
}

void quotas() {
    Environment env;
    const auto plan = env.single();
    require(plan.open(scope, {1, 1}, env.context).status == memoryLimit,
            "resident allocations obey the explicit cap");
    auto run = env.open(plan, {1, runLimits.maximumBytes});
    WorkBudget noClaim(3);
    const auto blocked = run.next(noClaim);
    require(blocked.status == workLimit && !blocked.order && run.statistics().active == 0,
            "insufficient work to reserve claims leaves the invocation ready");
    const auto order = env.order(run);
    require(run.next(env.work).wait == MissionActionWait::concurrency,
            "concurrency cap precedes further dispatch");
    env.receive(run, order.ticket, accepted);
    WorkBudget shortReceipt(3);
    require(run.receive({order.ticket, succeeded, resultValue}, shortReceipt) == workLimit
                && run.statistics().active == 1 && !run.result(order.ticket.invocation),
            "insufficient receipt credit preserves claims and result");
    WorkBudget completeReceipt(4);
    require(run.receive({order.ticket, succeeded, resultValue}, completeReceipt) == ready
                && run.phase() == MissionActionPhase::succeeded,
            "one explicitly funded retry commits the result");
    std::printf("start_prefix=%llu receipt_credits=%llu run_bytes=%zu\n",
                static_cast<unsigned long long>(noClaim.used()),
                static_cast<unsigned long long>(completeReceipt.used()),
                run.statistics().residentBytes);
}

void missionBridge() {
    Environment env;
    const auto plan = env.single();
    const std::array outputs{MissionActionOutput{0, outputFact}};
    const MissionActionBinding binding{
        plan, runLimits, successEvent, errorEvent, stopEvent, outputs};
    const auto machine = actionMachine(env, binding, false);
    require(machine.open(missionLimits, env.context).status == invalidInput,
            "an attached action requires the host's unique instance identity");
    auto baseline = machine.open(missionLimits, env.context, {}, 600).instance.value();
    auto mission = machine.open(missionLimits, env.context, {}, 601).instance.value();
    require(mission.post({successEvent, {}}, env.work) == MissionPostStatus::invalidInput,
            "the host cannot forge an action completion via the external FIFO");
    for (auto* instance : {&baseline, &mission})
        require(instance->post({launchEvent, {}}, env.work) == MissionPostStatus::accepted,
                "enqueue the logical launch");
    Observation observation;
    const auto launched = baseline.advance({}, observation, env.context);
    require(launched.state == working && launched.outcome == MissionOutcome::transitioned,
            "funded transition installs its action run");
    auto memoryCap = missionLimits;
    memoryCap.maximumBytes = baseline.statistics().residentBytes - 1;
    auto constrained = machine.open(memoryCap, env.context, {}, 602).instance.value();
    const auto before = constrained.statistics().residentBytes;
    require(constrained.post({launchEvent, {}}, env.work) == MissionPostStatus::accepted
                && constrained.advance({}, observation, env.context).status == memoryLimit
                && constrained.state() == idleState && constrained.statistics().queuedEvents == 1
                && constrained.statistics().residentBytes == before
                && constrained.nextAction(env.work).phase == MissionActionPhase::idle,
            "root byte cap rolls back a provisional action and leaves the transition pending");
    WorkBudget shortLaunch(launched.statistics.work - 1);
    WorkContext shortContext{shortLaunch, env.memory};
    require(mission.advance({}, observation, shortContext).status == workLimit
                && mission.state() == idleState && mission.statistics().queuedEvents == 1
                && mission.nextAction(env.work).phase == MissionActionPhase::idle,
            "denied launch leaves the source state, event and action slot intact");
    require(mission.advance({}, observation, env.context).state == working,
            "explicit funded retry commits the launch");
    const auto first = mission.nextAction(env.work).order.value();
    require(first.ticket.scope == MissionActionScope{601, 1}
                && mission.post({exitEvent, {}}, env.work) == MissionPostStatus::accepted
                && mission.advance({}, observation, env.context).status == refused
                && mission.statistics().queuedEvents == 1,
            "an exit cannot release a running action or consume the external signal");
    require(mission.cancelAction(env.work) == ready
                && mission.nextAction(env.work).order->ticket == first.ticket
                && mission.receiveAction({first.ticket, cancelled, {}}, env.work) == ready
                && mission.resumeAction(env.work) == refused,
            "confirmed stop publishes a dedicated outcome before resumption");
    require(mission.advance({}, observation, env.context).event == stopEvent
                && mission.resumeAction(env.work) == ready,
            "the owner consumes the cancellation then explicitly resumes");
    const auto retry = mission.nextAction(env.work).order.value();
    require(retry.ticket.attempt > first.ticket.attempt
                && mission.receiveAction({first.ticket, accepted, {}}, env.work) == invalidInput
                && mission.receiveAction({retry.ticket, accepted, {}}, env.work) == ready,
            "the resumed host order uses a fresh correlated attempt");
    WorkBudget shortCompletion(5);
    require(mission.receiveAction({retry.ticket, succeeded, resultValue}, shortCompletion)
                    == workLimit
                && !mission.fact(outputFact, env.work).value
                && mission.advance({}, observation, env.context).status == refused,
            "denied result leaves the typed fact absent and the owner protected");
    require(mission.receiveAction({retry.ticket, succeeded, resultValue}, env.work) == ready
                && mission.fact(outputFact, env.work).value == resultValue
                && mission.statistics().queuedEvents == 1,
            "terminal receipt publishes output even while the external FIFO is full");
    const auto returned = mission.advance({}, observation, env.context);
    require(returned.event == successEvent && returned.state == idleState
                && mission.statistics().queuedEvents == 1
                && mission.advance({}, observation, env.context).outcome == MissionOutcome::ignored,
            "action result drives the described mission transition before external input");
    require(mission.post({launchEvent, {}}, env.work) == MissionPostStatus::accepted
                && mission.advance({}, observation, env.context).state == working,
            "a later action can reuse the same immutable plan");
    const auto nextRun = mission.nextAction(env.work).order.value();
    require(nextRun.ticket.scope == MissionActionScope{601, 2}
                && mission.receiveAction({retry.ticket, accepted, {}}, env.work) == invalidInput,
            "previous run receipts cannot cross the generation boundary");
    std::printf("mission_launch_credits=%llu mission_launch_bytes=%zu\n",
                static_cast<unsigned long long>(launched.statistics.work),
                baseline.statistics().residentBytes);
}

void mountedBridge() {
    Environment env;
    const auto plan = env.single();
    const std::array outputs{MissionActionOutput{0, outputFact}};
    const MissionActionBinding binding{
        plan, runLimits, successEvent, errorEvent, stopEvent, outputs};
    const auto child = actionMachine(env, binding, true);
    const std::array inputs{MissionEventPort{launchEvent, launchEvent}};
    const std::array returned{MissionOutputPort{outputFact, outputFact}};
    constexpr MissionEventId childCompleted{31};
    const auto root =
        StateMachineBuilder(12, machineLimits, env.context)
            .initial(idleState)
            .state(idleState)
            .state(finalState, true)
            .event(launchEvent, unit)
            .event(exitEvent, unit)
            .event(childCompleted, unit)
            .fact(outputFact, integer)
            .mount({idleState, child, childCompleted, {8192, 4096, 0}, inputs, returned})
            .transition({idleState, exitEvent, finalState})
            .transition({idleState,
                         childCompleted,
                         finalState,
                         0,
                         MissionValueMatch{outputFact, resultValue}})
            .build()
            .machine.value();
    require(root.open(missionLimits, env.context).status == invalidInput,
            "action owner requirement propagates through immutable mounted definitions");
    auto mission = root.open(missionLimits, env.context, {}, 700).instance.value();
    Observation observation;
    require(mission.post({launchEvent, {}}, env.work) == MissionPostStatus::accepted
                && mission.advance({}, observation, env.context).submachineDepth == 1,
            "the mounted machine launches within its own scope");
    const auto order = mission.nextAction(env.work).order.value();
    require(order.ticket.scope.owner == 700
                && mission.post({exitEvent, {}}, env.work) == MissionPostStatus::accepted
                && mission.advance({}, observation, env.context).status == refused,
            "ancestor exit is protected by the mounted action owner");
    require(mission.receiveAction({order.ticket, accepted, {}}, env.work) == ready
                && mission.receiveAction({order.ticket, succeeded, resultValue}, env.work) == ready
                && !mission.fact(outputFact, env.work).value,
            "action output stays in the mounted scope until terminal return");
    require(mission.advance({}, observation, env.context).submachineDepth == 1
                && mission.fact(outputFact, env.work).value == resultValue
                && mission.advance({}, observation, env.context).state == finalState,
            "the mounted event finishes before the parent reads its typed return");

    const auto instant = StateMachineBuilder(13, machineLimits, env.context)
                             .initial(finalState)
                             .state(finalState, true)
                             .build()
                             .machine.value();
    const auto simultaneous =
        StateMachineBuilder(14, machineLimits, env.context)
            .initial(idleState)
            .state(idleState)
            .state(working)
            .state(finalState, true)
            .event(launchEvent, unit)
            .event(childCompleted, unit)
            .event(successEvent, unit)
            .event(errorEvent, unit)
            .event(stopEvent, unit)
            .fact(outputFact, integer)
            .mount({working, instant, childCompleted, {8192, 4096, 0}, {}, {}})
            .act({idleState, launchEvent, working}, binding)
            .transition({working, childCompleted, finalState})
            .transition({working, successEvent, idleState})
            .build()
            .machine.value();
    auto both = simultaneous.open(missionLimits, env.context, {}, 701).instance.value();
    require(both.post({launchEvent, {}}, env.work) == MissionPostStatus::accepted
                && both.advance({}, observation, env.context).state == working,
            "one transition installs both the action and the child");
    const auto active = both.nextAction(env.work).order.value();
    require(both.advance({}, observation, env.context).status == refused,
            "child completion cannot bypass an active action's claims");
    require(both.receiveAction({active.ticket, accepted, {}}, env.work) == ready
                && both.receiveAction({active.ticket, succeeded, resultValue}, env.work) == ready
                && both.advance({}, observation, env.context).event == successEvent
                && both.state() == idleState
                && both.advance({}, observation, env.context).outcome == MissionOutcome::idle,
            "action result unblocks the exit and retires the old child completion");
}
}

int main(int argc, char** argv) {
    const auto category = argc == 2 ? std::string_view(argv[1]) : std::string_view{};
    try {
        if (category == "schemas")
            schemas();
        else if (category == "cancellation")
            cancellation();
        else if (category == "sequence")
            sequence();
        else if (category == "parallel") {
            parallel();
            mountedBridge();
        } else if (category == "quotas") {
            quotas();
            missionBridge();
        } else
            throw std::runtime_error("unknown mission action category");
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
