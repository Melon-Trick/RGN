// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/mission/state_machine.h>
#include <array>
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <string_view>

namespace {
using namespace rgn;
using enum DecisionStatus;
using enum ConditionTruth;
using namespace std::chrono_literals;

constexpr MissionStateId readyState{10}, running{20}, done{30}, alternate{40};
constexpr MissionEventId start{100}, stop{110}, enable{120}, measured{130};
constexpr MissionFactId count{200}, allowed{210}, sample{220};
constexpr StateMachineLimits machineLimits{2048, 16, 16, 2048, 32, 1048576};
constexpr MissionInstanceLimits instanceLimits{2, 4096, 4096};

void require(bool passed, const char* message) {
    if (!passed)
        throw std::runtime_error(message);
}

struct Environment {
    WorkBudget work{1048576};
    std::pmr::memory_resource& memory = *std::pmr::new_delete_resource();
    WorkContext context{work, memory};
    StateMachineBuilder builder(StateMachineLimits limits = machineLimits) {
        return StateMachineBuilder(7, limits, context);
    }
    Condition guard(PredicateId id) {
        return ConditionBuilder({8, 4, 4096}, work, memory).test(id).build().condition.value();
    }
};

struct Observation final : MissionObservation {
    ConditionTruth truth{trueValue};
    unsigned called{};
    PredicateId last{};
    MissionTime lastTime{};
    MissionInstance* instance{};
    bool scratch{}, throws{};
    ConditionReading
    read(PredicateId id, const MissionObservationView& view, WorkContext& context) override {
        ++called;
        last = id;
        lastTime = view.time;
        if (throws)
            throw std::runtime_error("observation failed");
        if (scratch) {
            try {
                auto* memory = context.memory.allocate(instanceLimits.maximumScratchBytes + 1);
                context.memory.deallocate(memory, instanceLimits.maximumScratchBytes + 1);
            } catch (const std::bad_alloc&) {}
        }
        if (instance) {
            require(view.instance.state() == readyState && view.event.id == start,
                    "observation sees committed state and selected event");
            require(view.instance.fact(count, context.work).value == MissionValue{std::int64_t{5}},
                    "guard sees original facts");
            require(instance->post({stop, {}}, context.work) == MissionPostStatus::busy
                        && instance->setFact({count, MissionValue{std::int64_t{77}}}, context.work)
                               == refused
                        && instance->advance(view.time, *this, context).status == refused,
                    "reentrant operations must refuse before mutation");
        }
        return {ready, truth};
    }
};

MissionStep advance(MissionInstance& instance,
                    Observation& observation,
                    MissionTime time,
                    std::uint64_t limit = 4096) {
    WorkBudget work(limit);
    WorkContext context{work, *std::pmr::new_delete_resource()};
    auto result = instance.advance(time, observation, context);
    require(result.statistics.work == work.used(), "measured work includes selection and commits");
    return result;
}

void definition() {
    Environment env;
    require(env.builder().state(readyState).build().status == invalidInput,
            "missing initial reference");
    require(env.builder().initial(readyState).state(readyState).state(readyState).build().status
                == invalidInput,
            "duplicate state reference");
    require(env.builder()
                    .initial(readyState)
                    .state(readyState)
                    .event(start, MissionValueKind::unit)
                    .event(start, MissionValueKind::boolean)
                    .build()
                    .status
                == invalidInput,
            "duplicate event schema");
    require(env.builder()
                    .initial(readyState)
                    .state(readyState)
                    .fact(count, MissionValueKind::real)
                    .fact(count, MissionValueKind::real)
                    .build()
                    .status
                == invalidInput,
            "duplicate fact schema");
    require(env.builder()
                    .initial(readyState)
                    .state(readyState)
                    .event(start, MissionValueKind::unit)
                    .transition({readyState, start, done})
                    .build()
                    .status
                == invalidInput,
            "unresolved destination");
    require(env.builder()
                    .initial(done)
                    .state(done, true)
                    .state(readyState)
                    .event(start, MissionValueKind::unit)
                    .transition({done, start, readyState})
                    .build()
                    .status
                == invalidInput,
            "terminal transition rejected");
    auto builder = env.builder();
    const auto machine = builder.transition({readyState, start, done})
                             .event(start, MissionValueKind::unit)
                             .state(done, true)
                             .initial(readyState)
                             .state(readyState)
                             .build();
    require(machine.status == ready && machine.machine->revision() == 7,
            "forward declarations resolve and publish revision");
    require(builder.build().status == invalidInput, "builder seals once");
    auto terminal = env.builder().initial(done).state(done, true).build().machine.value();
    auto instance = terminal.open(instanceLimits, env.context).instance.value();
    Observation observation;
    require(instance.terminal()
                && instance.post({start, {}}, env.work) == MissionPostStatus::terminal
                && advance(instance, observation, 1ns).outcome == MissionOutcome::terminal,
            "initial terminal is a valid closed machine");
}

void priority() {
    Environment env;
    const auto machine = env.builder()
                             .initial(readyState)
                             .state(readyState)
                             .state(running)
                             .state(done, true)
                             .state(alternate, true)
                             .event(start, MissionValueKind::integer)
                             .event(stop, MissionValueKind::unit)
                             .transition({readyState, start, running, -1})
                             .transition({readyState,
                                          start,
                                          done,
                                          3,
                                          MissionValueMatch{{}, MissionValue{std::int64_t{9}}},
                                          env.guard({3})})
                             .transition({readyState, start, alternate, 3, {}, env.guard({4})})
                             .build()
                             .machine.value();
    auto first = machine.open(instanceLimits, env.context).instance.value();
    Observation observation;
    observation.truth = unknown;
    require(first.post({start, MissionValue{std::int64_t{9}}}, env.work)
                    == MissionPostStatus::accepted
                && first.post({stop, {}}, env.work) == MissionPostStatus::accepted,
            "events enter the bounded queue in order");
    const auto waiting = advance(first, observation, 2ns);
    require(waiting.status == waitingForObservation && waiting.transition == 1
                && waiting.state == readyState && waiting.event == start && observation.called == 1
                && observation.last == PredicateId{3} && observation.lastTime == 2ns
                && first.statistics().queuedEvents == 2,
            "first tied guard suspends before later guards or events");
    observation.truth = trueValue;
    const auto taken = advance(first, observation, 3ns);
    require(taken.outcome == MissionOutcome::transitioned && taken.state == done
                && taken.transition == 1 && first.terminal()
                && first.statistics().queuedEvents == 1,
            "first tied guard wins after explicit retry");

    auto second = machine.open(instanceLimits, env.context).instance.value();
    require(second.post({start, MissionValue{std::int64_t{1}}}, env.work)
                == MissionPostStatus::accepted,
            "post second input");
    observation.called = 0;
    const auto match = advance(second, observation, 1ns);
    require(match.state == alternate && match.transition == 2 && observation.called == 1
                && observation.last == PredicateId{4},
            "typed match rejects before invoking a host predicate");
    auto third = machine.open(instanceLimits, env.context).instance.value();
    require(third.post({start, MissionValue{std::int64_t{9}}}, env.work)
                == MissionPostStatus::accepted,
            "post to enable fallback");
    observation.truth = falseValue;
    require(advance(third, observation, 4ns).transition == 0 && third.state() == running,
            "lower priority runs after both false guards");
}

void instances() {
    Environment env;
    auto firstWrite = MissionFactWrite{count, MissionValue{std::int64_t{8}}};
    auto machine = env.builder()
                       .initial(readyState)
                       .state(readyState)
                       .state(running)
                       .state(done, true)
                       .fact(count, MissionValueKind::integer, MissionValue{std::int64_t{5}})
                       .event(start, MissionValueKind::unit)
                       .event(stop, MissionValueKind::unit)
                       .event(enable, MissionValueKind::unit)
                       .transition({readyState, start, running, 0, {}, env.guard({1})},
                                   std::span(&firstWrite, 1))
                       .transition({running, stop, done})
                       .build()
                       .machine;
    auto first = machine->open(instanceLimits, env.context).instance.value();
    auto second = machine->open(instanceLimits, env.context).instance.value();
    machine.reset();
    firstWrite.value = MissionValue{std::int64_t{70}};
    require(first.post({enable, {}}, env.work) == MissionPostStatus::accepted
                && first.post({start, {}}, env.work) == MissionPostStatus::accepted
                && first.post({stop, {}}, env.work) == MissionPostStatus::queueFull,
            "queue full leaves earlier entries intact");
    Observation observation;
    const auto ignored = advance(first, observation, 1ns);
    require(ignored.outcome == MissionOutcome::ignored && ignored.event == enable,
            "a miss removes exactly the head");
    require(first.post({stop, {}}, env.work) == MissionPostStatus::accepted,
            "bounded queue wraps and reuses free space");
    observation.instance = &first;
    require(advance(first, observation, 2ns).state == running, "first instance transitions");
    require(first.fact(count, env.work).value == MissionValue{std::int64_t{8}}
                && second.fact(count, env.work).value == MissionValue{std::int64_t{5}}
                && first.statistics().residentBytes == second.statistics().residentBytes
                && second.state() == readyState && second.revision() == 7,
            "definition lifetime and stable memory per isolated instance");
    require(advance(first, observation, 1ns).status == invalidInput
                && first.statistics().queuedEvents == 1,
            "regressing time does not pop the head");
    require(advance(first, observation, 3ns).state == done && second.statistics().queuedEvents == 0
                && advance(second, observation, 1ns).outcome == MissionOutcome::idle,
            "same graph advances independently across instances");
}

void values() {
    Environment env;
    const auto nan = std::numeric_limits<double>::quiet_NaN();
    require(env.builder().fact(sample, MissionValueKind::real, MissionValue{nan}).build().status
                == invalidInput,
            "reject nonfinite fact at setup");
    const auto mismatch =
        env.builder()
            .initial(readyState)
            .state(readyState)
            .state(done, true)
            .event(start, MissionValueKind::integer)
            .transition({readyState, start, done, 0, MissionValueMatch{{}, MissionValue{true}}})
            .build();
    require(mismatch.status == invalidInput, "reject select case with the wrong payload kind");
    const auto malformedWrite = MissionFactWrite{allowed, MissionValue{std::int64_t{1}}};
    const auto invalidWrite =
        env.builder()
            .initial(readyState)
            .state(readyState)
            .state(done, true)
            .event(start, MissionValueKind::unit)
            .fact(allowed, MissionValueKind::boolean)
            .transition({readyState, start, done}, std::span(&malformedWrite, 1))
            .build();
    require(invalidWrite.status == invalidInput, "reject writes of another kind at build");
    const auto machine =
        env.builder()
            .initial(readyState)
            .state(readyState)
            .state(done, true)
            .fact(allowed, MissionValueKind::boolean)
            .fact(sample, MissionValueKind::real, MissionValue{0.5})
            .event(measured, MissionValueKind::real)
            .transition(
                {readyState, measured, done, 0, MissionValueMatch{allowed, MissionValue{true}}})
            .build()
            .machine.value();
    auto instance = machine.open(instanceLimits, env.context).instance.value();
    require(instance.post({measured, MissionValue{false}}, env.work)
                    == MissionPostStatus::invalidInput
                && instance.post({measured, MissionValue{nan}}, env.work)
                       == MissionPostStatus::invalidInput
                && instance.post({start, {}}, env.work) == MissionPostStatus::invalidInput
                && instance.statistics().queuedEvents == 0
                && instance.fact(sample, env.work).value == MissionValue{0.5}
                && instance.fact(allowed, env.work).status == ready
                && !instance.fact(allowed, env.work).value
                && instance.fact(count, env.work).status == invalidInput,
            "declared typed facts distinguish unknown IDs and absent values");
    require(instance.post({measured, MissionValue{0.25}}, env.work) == MissionPostStatus::accepted,
            "finite real event validates");
    Observation observation;
    require(advance(instance, observation, 1ns).status == waitingForObservation
                && instance.setFact(malformedWrite, env.work) == invalidInput
                && instance.setFact({allowed, MissionValue{true}}, env.work) == ready
                && advance(instance, observation, 2ns).state == done && observation.called == 0,
            "typed fact match resumes after explicitly updating the missing value");
}

void dispatchCost(Environment& env, const MissionInstanceStatistics& small) {
    auto builder = env.builder();
    constexpr std::size_t unrelatedStates = 1024;
    builder.initial(readyState)
        .state(readyState)
        .state(done, true)
        .event(start, MissionValueKind::unit)
        .fact(count, MissionValueKind::integer)
        .fact(allowed, MissionValueKind::boolean)
        .transition({readyState, start, done});
    for (std::size_t index = 0; index < unrelatedStates; ++index) {
        const MissionStateId other{1000 + index};
        builder.state(other).transition({other, start, done});
    }
    auto machine = builder.build().machine.value();
    auto instance = machine.open(instanceLimits, env.context).instance.value();
    require(instance.post({start, {}}, env.work) == MissionPostStatus::accepted,
            "post measured step");
    Observation observation;
    const auto result = advance(instance, observation, 1ns);
    const auto memory = instance.statistics();
    require(result.state == done && result.statistics.work < 32
                && memory.residentBytes == small.residentBytes
                && memory.peakBytes == small.peakBytes && result.statistics.peakScratchBytes == 0,
            "sparse dispatch scales logarithmically without copying the graph");
    std::printf("transitions=%zu step_credits=%llu instance_bytes=%zu peak_bytes=%zu scratch=%zu\n",
                unrelatedStates + 1,
                static_cast<unsigned long long>(result.statistics.work),
                memory.residentBytes,
                memory.peakBytes,
                result.statistics.peakScratchBytes);
}

void resources() {
    Environment env;
    auto limits = machineLimits;
    limits.maximumStates = 0;
    require(env.builder(limits).state(readyState).build().status == nodeLimit,
            "bound declared states");
    limits.maximumBytes = 0;
    require(env.builder(limits).state(readyState).build().status == memoryLimit,
            "bound setup bytes");
    const std::array writes{MissionFactWrite{count, MissionValue{std::int64_t{9}}},
                            MissionFactWrite{allowed, MissionValue{true}}};
    auto machine = env.builder()
                       .initial(readyState)
                       .state(readyState)
                       .state(done, true)
                       .fact(count, MissionValueKind::integer, MissionValue{std::int64_t{5}})
                       .fact(allowed, MissionValueKind::boolean)
                       .event(start, MissionValueKind::unit)
                       .transition({readyState, start, done, 0, {}, env.guard({0})}, writes)
                       .build()
                       .machine.value();
    require(machine.open({4096, instanceLimits.maximumBytes, instanceLimits.maximumScratchBytes},
                         env.context)
                    .status
                == memoryLimit,
            "resident queue quota rejects the whole instance");
    auto instance = machine.open(instanceLimits, env.context).instance.value();
    require(instance.post({start, {}}, env.work) == MissionPostStatus::accepted, "enqueue work");
    Observation observation;
    observation.scratch = true;
    const auto outOfMemory = advance(instance, observation, 1ns);
    observation.scratch = false;
    observation.throws = true;
    const auto exception = advance(instance, observation, 2ns);
    observation.throws = false;
    const auto noCommit = advance(instance, observation, 3ns, 8);
    require(outOfMemory.status == memoryLimit && exception.status == callbackFailure
                && noCommit.status == workLimit && noCommit.transition == 0
                && noCommit.outcome == MissionOutcome::blocked && instance.state() == readyState
                && instance.statistics().queuedEvents == 1
                && !instance.fact(allowed, env.work).value
                && instance.fact(count, env.work).value == MissionValue{std::int64_t{5}},
            "scratch, callback and commit refusals preserve both facts and input");
    const auto committed = advance(instance, observation, 2ns);
    require(committed.state == done && committed.statistics.work == 9
                && instance.statistics().queuedEvents == 0
                && instance.fact(count, env.work).value == MissionValue{std::int64_t{9}}
                && instance.fact(allowed, env.work).value == MissionValue{true},
            "only funded commit publishes both facts and removes the event");
    dispatchCost(env, instance.statistics());
}
}

int main(int argc, char** argv) {
    const auto category = argc == 2 ? std::string_view(argv[1]) : std::string_view{};
    try {
        if (category == "definition")
            definition();
        else if (category == "priority")
            priority();
        else if (category == "instances")
            instances();
        else if (category == "values")
            values();
        else if (category == "resources")
            resources();
        else
            throw std::runtime_error("unknown state machine category");
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
