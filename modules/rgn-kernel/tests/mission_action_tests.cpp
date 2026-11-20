// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/mission/action.h>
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
        else if (category == "parallel")
            parallel();
        else if (category == "quotas")
            quotas();
        else
            throw std::runtime_error("unknown mission action category");
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
