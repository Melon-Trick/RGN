// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/mission/state_machine.h>
#include <array>
#include <cstdio>
#include <stdexcept>
#include <string_view>

namespace {
using namespace rgn;
using namespace std::chrono_literals;
using enum DecisionStatus;

constexpr MissionStateId root{10}, branch{20}, first{30}, second{40}, outside{50}, final{60};
constexpr MissionEventId next{1}, leave{2}, resume{3}, restart{4};
constexpr MissionEventId quick{5}, cancelled{6}, tied{7}, late{8};
constexpr MissionFactId flag{1};
constexpr StateMachineLimits machineLimits{64, 16, 16, 64, 64, 65536, 3, 8};
constexpr MissionInstanceLimits instanceLimits{4, 4096, 4096, 8};

void require(bool passed, const char* message) {
    if (!passed)
        throw std::runtime_error(message);
}

struct Observation final : MissionObservation {
    ConditionTruth truth{ConditionTruth::falseValue};
    std::size_t calls{};
    std::optional<std::size_t> timer;
    ConditionReading read(PredicateId, const MissionObservationView& input, WorkContext&) override {
        ++calls;
        timer = input.timer;
        return {ready, truth};
    }
};

struct Environment {
    WorkBudget work{65536};
    std::pmr::memory_resource& memory = *std::pmr::new_delete_resource();
    WorkContext context{work, memory};
    Observation observation;

    StateMachineBuilder builder(StateMachineLimits limits = machineLimits) {
        return StateMachineBuilder(4, limits, context);
    }

    StateMachine machine(MissionHistory history, MissionStateId start = root) {
        const auto guard = ConditionBuilder({4, 4, 4096}, work, memory).test({1}).build().condition;
        const std::array writes{MissionFactWrite{flag, MissionValue{true}}};
        return builder()
            .initial(start)
            .child(branch, second, true)
            .compound(branch, first, MissionHistory::none, root)
            .child(branch, first)
            .compound(root, branch, history)
            .state(outside)
            .state(final, true)
            .fact(flag, MissionValueKind::boolean, MissionValue{false})
            .event(next, MissionValueKind::unit)
            .event(leave, MissionValueKind::unit)
            .event(resume, MissionValueKind::unit)
            .event(restart, MissionValueKind::unit)
            .transition({first, next, final, 0, {}, guard})
            .transition({first, next, second, -1})
            .transition({root, next, outside, 99})
            .transition({root, leave, outside}, writes)
            .transition({outside, resume, root, 0, {}, {}, MissionEntry::history})
            .transition({outside, restart, root})
            .build()
            .machine.value();
    }

    void post(MissionInstance& instance, MissionEventId event) {
        require(instance.post({event, {}}, work) == MissionPostStatus::accepted, "event accepted");
    }

    MissionStep
    step(MissionInstance& instance, MissionTime time = 0ns, std::uint64_t limit = 65536) {
        WorkBudget credits(limit);
        WorkContext operation{credits, memory};
        const auto result = instance.advance(time, observation, operation);
        require(result.statistics.work == credits.used(), "reported work includes hierarchy");
        return result;
    }

    MissionStep send(MissionInstance& instance, MissionEventId event) {
        post(instance, event);
        return step(instance);
    }
};

void structure() {
    Environment env;
    require(env.builder().initial(root).state(root).child(root, first).build().status
                == invalidInput,
            "parent requires a declared initial child");
    require(env.builder().initial(root).compound(root, first).state(first).build().status
                == invalidInput,
            "default child must be attached to its own parent");
    require(env.builder()
                    .initial(outside)
                    .state(outside)
                    .compound(root, branch, MissionHistory::none, branch)
                    .compound(branch, root, MissionHistory::none, root)
                    .build()
                    .status
                == invalidInput,
            "detect cycles even outside the initial tree");
    require(env.builder().initial(first).compound(root, first).child(root, first).build().status
                == invalidInput,
            "global initial state must be at the root");
    auto shallow = machineLimits;
    shallow.maximumNesting = 1;
    require(env.builder(shallow)
                    .initial(root)
                    .compound(root, branch)
                    .compound(branch, first, MissionHistory::none, root)
                    .child(branch, first)
                    .build()
                    .status
                == depthLimit,
            "setup explicitly bounds parent links");
    require(env.builder()
                    .initial(root)
                    .compound(root, first)
                    .child(root, first)
                    .state(outside)
                    .event(resume, MissionValueKind::unit)
                    .transition({outside, resume, root, 0, {}, {}, MissionEntry::history})
                    .build()
                    .status
                == invalidInput,
            "resume requires configured history");
}

void history() {
    Environment env;
    for (const auto mode : {MissionHistory::shallow, MissionHistory::deep}) {
        const auto machine = env.machine(mode);
        auto instance = machine.open(instanceLimits, env.context).instance.value();
        auto neverVisited = machine.open(instanceLimits, env.context).instance.value();
        require(instance.state() == first, "entry resolves the default branch to its leaf");
        env.observation.truth = ConditionTruth::unknown;
        env.post(instance, next);
        require(env.step(instance).status == waitingForObservation && instance.state() == first
                    && instance.statistics().queuedEvents == 1,
                "an unknown leaf guard keeps precedence over ancestors");
        env.observation.truth = ConditionTruth::falseValue;
        require(
            env.step(instance).state == second && !instance.terminal(),
            "a child candidate wins over a higher-priority ancestor and nested final stays live");
        require(env.send(instance, leave).state == outside
                    && instance.fact(flag, env.work).value == MissionValue{true},
                "ancestor handles exit from its final child");
        require(env.send(instance, resume).state == (mode == MissionHistory::deep ? second : first),
                "shallow history restores the immediate child; deep restores the visited leaf");
        require(env.send(neverVisited, leave).state == outside
                    && env.send(neverVisited, resume).state == first,
                "shared definitions keep history isolated");
        require(env.send(instance, leave).state == outside
                    && env.send(instance, restart).state == first,
                "ordinary entry follows the default branch");
        env.observation.truth = ConditionTruth::trueValue;
        require(env.send(instance, next).state == final && instance.terminal(),
                "a top-level final state closes the mission");
    }
    const auto definition = env.machine(MissionHistory::deep, outside);
    auto unvisited = definition.open(instanceLimits, env.context).instance.value();
    require(env.send(unvisited, resume).state == first,
            "history entry follows the initial leaf before the first visit");
}

void timers() {
    Environment env;
    const auto guard =
        ConditionBuilder({4, 4, 4096}, env.work, env.memory).test({1}).build().condition;
    const auto machine = env.builder()
                             .initial(root)
                             .compound(root, first)
                             .child(root, first)
                             .child(root, second)
                             .state(outside)
                             .event(quick, MissionValueKind::unit)
                             .event(cancelled, MissionValueKind::unit)
                             .event(tied, MissionValueKind::unit)
                             .event(late, MissionValueKind::unit)
                             .event(leave, MissionValueKind::unit)
                             .after(first, quick, 5ns)
                             .after(root, tied, 5ns)
                             .after(first, cancelled, 5ns)
                             .after(root, late, 20ns)
                             .after(second, late, 30ns)
                             .transition({first, quick, second, 0, {}, guard})
                             .transition({root, leave, outside})
                             .build()
                             .machine.value();
    auto instance = machine.open(instanceLimits, env.context, 100ns).instance.value();
    require(instance.statistics().activeTimers == 4 && instance.statistics().nextDeadline == 105ns,
            "initial path arms exactly the relevant deadlines");
    const auto idle = env.step(instance, 104ns);
    require(idle.outcome == MissionOutcome::idle && idle.statistics.work == 1,
            "a tick before the nearest deadline does constant work");
    env.post(instance, leave);
    env.observation.truth = ConditionTruth::unknown;
    const auto suspended = env.step(instance, 105ns);
    require(suspended.status == waitingForObservation && suspended.timer == 0
                && env.observation.timer == 0 && instance.statistics().queuedEvents == 1
                && instance.statistics().activeTimers == 4,
            "first due timer takes precedence and remains pending on refusal");
    env.observation.truth = ConditionTruth::trueValue;
    require(env.step(instance, 106ns).state == second && instance.statistics().activeTimers == 3
                && instance.statistics().nextDeadline == 105ns,
            "changing descendants cancels exited timers and keeps ancestor dates");
    const auto secondDeadline = env.step(instance, 106ns);
    require(secondDeadline.timer == 1 && secondDeadline.event == tied
                && instance.statistics().nextDeadline == 120ns,
            "one timer per step with stable tie order; the exited third timer never fires");
    const auto external = env.step(instance, 106ns);
    require(external.state == outside && !external.timer && instance.statistics().activeTimers == 0
                && !instance.statistics().nextDeadline && instance.statistics().queuedEvents == 0
                && env.step(instance, 200ns).outcome == MissionOutcome::idle,
            "exit clears all outstanding owned timers");
    require(env.builder().after(first, quick, 0ns).build().status == invalidInput,
            "timer delay must be positive");
    require(env.builder()
                    .initial(first)
                    .state(first)
                    .event(quick, MissionValueKind::boolean)
                    .after(first, quick, 1ns)
                    .build()
                    .status
                == invalidInput,
            "timer uses a declared unit event");
    require(machine.open(instanceLimits, env.context, MissionTime::max()).status == invalidInput,
            "initial deadline must fit the host time domain");
    auto constrained = instanceLimits;
    constrained.maximumActiveTimers = 3;
    require(machine.open(constrained, env.context).status == nodeLimit,
            "armed timers obey the explicit cap");

    const auto timed = env.builder()
                           .initial(outside)
                           .state(outside)
                           .state(first)
                           .fact(flag, MissionValueKind::boolean, MissionValue{false})
                           .event(next, MissionValueKind::unit)
                           .event(late, MissionValueKind::unit)
                           .after(first, late, 2ns)
                           .transition({outside, next, first},
                                       std::array{MissionFactWrite{flag, MissionValue{true}}})
                           .build()
                           .machine.value();
    constrained.maximumActiveTimers = 0;
    auto capped = timed.open(constrained, env.context).instance.value();
    auto finite = timed.open(instanceLimits, env.context).instance.value();
    env.post(capped, next);
    env.post(finite, next);
    require(env.step(capped, 1ns).status == nodeLimit
                && env.step(finite, MissionTime::max()).status == invalidInput,
            "timer capacity and time overflow refuse a live step");
    for (const auto* refused : {&capped, &finite})
        require(refused->state() == outside && refused->statistics().queuedEvents == 1
                    && refused->statistics().activeTimers == 0
                    && refused->fact(flag, env.work).value == MissionValue{false},
                "timer refusal preserves the source, input and facts");
    require(env.step(finite, 1ns).state == first && finite.statistics().nextDeadline == 3ns,
            "explicit retry publishes the state and scheduled timer together");
}

void resources() {
    Environment env;
    const auto machine = env.machine(MissionHistory::deep);
    auto baseline = machine.open(instanceLimits, env.context).instance.value();
    auto limited = machine.open(instanceLimits, env.context).instance.value();
    require(env.send(baseline, next).state == second && env.send(limited, next).state == second,
            "prepare equivalent active paths");
    const auto success = env.send(baseline, leave);
    env.post(limited, leave);
    const auto blocked = env.step(limited, 1ns, success.statistics.work - 1);
    require(blocked.status == workLimit && blocked.transition == success.transition
                && limited.state() == second && limited.statistics().queuedEvents == 1
                && limited.fact(flag, env.work).value == MissionValue{false},
            "refusing path preparation leaves the event and logical writes untouched");
    require(env.step(limited, 1ns).state == outside && env.send(baseline, resume).state == second,
            "a funded commit publishes the exit and remembers the last leaf");
    env.post(limited, resume);
    require(env.step(limited, 1ns).state == second
                && limited.statistics().residentBytes == baseline.statistics().residentBytes,
            "history commit shares work and preallocated storage with the runtime");
    std::printf("depth=2 exit_credits=%llu instance_bytes=%zu exit_scratch=%zu\n",
                static_cast<unsigned long long>(success.statistics.work),
                limited.statistics().residentBytes,
                success.statistics.peakScratchBytes);
}
}

int main(int argc, char** argv) {
    const auto category = argc == 2 ? std::string_view(argv[1]) : std::string_view{};
    try {
        if (category == "structure")
            structure();
        else if (category == "history")
            history();
        else if (category == "timers")
            timers();
        else if (category == "resources")
            resources();
        else
            throw std::runtime_error("unknown mission hierarchy category");
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
