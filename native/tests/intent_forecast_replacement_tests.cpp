#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/avoidance/intents/intent_admission_policy.h>
#include <rgn/motion/avoidance/intents/intent_forecast_collision.h>
#include <rgn/motion/avoidance/intents/intent_forecast_replacement.h>
#include <rgn/motion/avoidance/intents/intent_forecast_strategy.h>
#include <rgn/motion/avoidance/intents/intent_preparation.h>
#include <rgn/motion/avoidance/intents/motion_intent_cache.h>
#include <rgn/motion/avoidance/intents/stopping_pair_improvement.h>
#include <rgn/motion/avoidance/physical_avoidance_intents.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/following/navigation_progress_monitor.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <exception>
#include <iostream>
#include <memory>
#include <memory_resource>
#include <optional>
#include <span>
#include <utility>
#include <vector>

#include "physical_intent_fixture.h"
using namespace physical_intent_test;
namespace {
class FaultResource final : public std::pmr::memory_resource {
public:
    std::optional<std::size_t> failAfter, cancelAfter;
    std::shared_ptr<std::atomic_bool> flag;
    std::size_t calls{};

private:
    void* do_allocate(std::size_t bytes, std::size_t alignment) override {
        const auto call = calls++;
        if (failAfter && call == *failAfter)
            throw std::bad_alloc{};
        if (cancelAfter && call == *cancelAfter)
            flag->store(true);
        return std::pmr::new_delete_resource()->allocate(bytes, alignment);
    }
    void do_deallocate(void* value, std::size_t bytes, std::size_t alignment) override {
        std::pmr::new_delete_resource()->deallocate(value, bytes, alignment);
    }
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this == &other;
    }
};
struct DefaultResource {
    std::pmr::memory_resource* previous;
    explicit DefaultResource(FaultResource& value)
        : previous(std::pmr::set_default_resource(&value)) {}
    DefaultResource(const DefaultResource&) = delete;
    DefaultResource& operator=(const DefaultResource&) = delete;
    DefaultResource(DefaultResource&&) = delete;
    DefaultResource& operator=(DefaultResource&&) = delete;
    ~DefaultResource() {
        std::pmr::set_default_resource(previous);
    }
};
struct Group {
    FaultResource upstream;
    DefaultResource resource{upstream};
    Fixture fixture;
    AvoidanceIntentSettings settings;
    MotionIntentCache cache{settings, fixture.runtime.timeStep()};
    AvoidanceIntentResult result;
    Vec3 command;
    explicit Group(Vec3 axis = {1, 0, 0},
                   float scale = 1,
                   int near = -1,
                   std::shared_ptr<RetainedMemoryBudget> shared = {},
                   std::size_t count = 3)
        : settings([&] {
              AvoidanceIntentSettings value;
              value.execution.memoryBudget = std::move(shared);
              return value;
          }()) {
        auto profile = fixture.profile;
        profile.radius *= scale;
        profile.height *= scale;
        profile.maximumSpeed *= scale;
        profile.maximumAcceleration *= scale;
        profile.maximumDeceleration *= scale;
        profile.maximumJerk *= scale;
        fixture.controller = MovementController(profile);
        Path path;
        path.points = {{{0, 0, 0}}, {axis * (3 * scale)}};
        require(fixture.controller.setMotionPlan(
                    MotionPlan::buildConstrained(path, fixture.support, profile.radius)),
                "group source route");
        command = axis * (fixture.runtime.agents[0].preferred.length() * scale);
        cache.actors.reserve(count);
        cache.commands.resize(count);
        for (std::size_t i = 0; i < count; ++i) {
            cache.actors.emplace_back(&cache.resource);
            auto& actor = cache.actors.back();
            actor.id = i + 1;
            actor.revision = 1;
            actor.plan = fixture.controller.motionPlan()->sharedPath();
            actor.observation = fixture.runtime.agents[0];
            actor.observation.index = i;
            actor.observation.profile = intentKinematicProfile(profile);
            actor.observation.radius = actor.observation.clearanceRadius = profile.radius;
            actor.observation.effectiveMaximumSpeed = profile.maximumSpeed;
            actor.observation.preferred = command;
            actor.observation.state.position = axis * (float(i) * 20 * scale);
            if (static_cast<int>(i) == near)
                actor.observation.state.position = axis * ((2 * profile.radius) + .0001F * scale);
            require(forecastIntentActor(
                        actor, &fixture.controller, cache, settings, result, true, Vec3{}),
                    "ordinary resting trajectory is physically generated");
            for (std::size_t j = 0; j < i; ++j)
                require(certifyIntentPair(actor, cache.actors[j], cache.timeStep, settings, result),
                        "ordinary baseline is pair-certified");
        }
        result = completeIntentForecast(cache, settings, result);
        require(result.status == AvoidanceIntentStatus::success, "ordinary group owns all holds");
    }
    void trial(IntentForecast& output, std::size_t slot, Vec3 velocity) {
        prepareIntentForecastTrial(output, cache.actors[slot]);
        require(forecastIntentActor(
                    output, &fixture.controller, cache, settings, result, true, velocity),
                "replacement trial is physically generated");
    }
};
struct Saved {
    std::vector<std::vector<NavigationTimedPoint>> points;
    std::vector<std::vector<MovementState>> states;
    std::vector<Vec3> commands;
    std::vector<const NavigationTimedPoint*> addresses;
    explicit Saved(const MotionIntentCache& cache)
        : commands(cache.commands.begin(), cache.commands.end()) {
        for (const auto& actor : cache.actors) {
            points.emplace_back(actor.points.begin(), actor.points.end());
            states.emplace_back(actor.states.begin(), actor.states.end());
            addresses.push_back(actor.points.data());
        }
    }
    void unchanged(const MotionIntentCache& cache) const {
        require(std::equal(commands.begin(), commands.end(), cache.commands.begin()),
                "commands unchanged");
        for (std::size_t i = 0; i < points.size(); ++i) {
            const auto& actor = cache.actors[i];
            require(actor.points.data() == addresses[i] && actor.points.size() == points[i].size()
                        && actor.states.size() == states[i].size(),
                    "ordinary buffers unchanged");
            for (std::size_t j = 0; j < points[i].size(); ++j)
                require(actor.points[j].position == points[i][j].position
                            && actor.points[j].seconds == points[i][j].seconds,
                        "ordinary holds unchanged");
            for (std::size_t j = 0; j < states[i].size(); ++j)
                require(intent_admission_detail::sameLinearState(actor.states[j], states[i][j])
                            && actor.states[j].forward == states[i][j].forward
                            && actor.states[j].up == states[i][j].up,
                        "ordinary states unchanged");
        }
    }
};
void forceGrowth(IntentForecast& trial, float step) {
    while (trial.points.size() < trial.points.capacity()) {
        trial.points.push_back(
            {trial.points.back().position, trial.points.back().seconds + double(step)});
        trial.states.push_back(trial.states.back());
    }
}
void verifyContinuousPairRefusal(Vec3 axis, float scale, int near) {
    Group group(axis, scale, near);
    auto& cache = group.cache;
    IntentForecast first(&cache.resource), second(&cache.resource);
    group.trial(first, 0, group.command);
    group.trial(second, 1, near == 1 ? -group.command : group.command);
    Saved old(cache);
    require(!replaceIntentForecastPair(cache, {0, 1}, first, second, group.settings, group.result)
                && group.result.status == AvoidanceIntentStatus::conflict,
            "reject replacement pair or third-body continuous collision");
    old.unchanged(cache);
}
void successesAndContinuousRefusals() {
    constexpr std::array axes{Vec3{1, 0, 0},
                              Vec3{-1, 0, 0},
                              Vec3{0, 1, 0},
                              Vec3{0, -1, 0},
                              Vec3{0, 0, 1},
                              Vec3{0, 0, -1}};
    for (auto axis : axes)
        for (float scale : {.125F, 1.F, 8.F}) {
            for (bool reverse : {false, true}) {
                Group group(axis, scale);
                auto& cache = group.cache;
                IntentForecast first(&cache.resource), second(&cache.resource);
                const IntentForecastPair pair =
                    reverse ? IntentForecastPair{1, 0} : IntentForecastPair{0, 1};
                group.trial(first, pair.first, group.command);
                group.trial(second, pair.second, group.command);
                const auto firstVelocity = first.states[1].velocity,
                           secondVelocity = second.states[1].velocity;
                const double oldEnd = cache.actors[2].points.back().seconds;
                const auto untouched = cache.actors[2].points.data();
                require(replaceIntentForecastPair(
                            cache, pair, first, second, group.settings, group.result),
                        "complete jointly certified trajectories replace both commands");
                require(cache.commands[pair.first] == firstVelocity
                            && cache.commands[pair.second] == secondVelocity,
                        "both published commands match their complete payloads");
                require(cache.actors[2].points.data() == untouched
                            && cache.actors[2].points.back().seconds >= oldEnd,
                        "untouched stationary hold extends without reallocation");
                for (std::size_t i = 0; i < 3; ++i)
                    for (std::size_t j = 0; j < i; ++j)
                        require(certifyIntentPair(cache.actors[i],
                                                  cache.actors[j],
                                                  cache.timeStep,
                                                  group.settings,
                                                  group.result),
                                "every pair remains continuously certified after replacement");
            }
            for (int near : {1, 2})
                verifyContinuousPairRefusal(axis, scale, near);
        }
}
void allocationAndCancellationBoundaries() {
    for (bool cancel : {false, true})
        for (std::size_t after : {0U, 1U}) {
            Group group;
            auto& cache = group.cache;
            IntentForecast first(&cache.resource), second(&cache.resource);
            group.trial(first, 0, group.command);
            group.trial(second, 1, group.command);
            forceGrowth(first, cache.timeStep);
            forceGrowth(second, cache.timeStep);
            Saved old(cache);
            group.upstream.calls = 0;
            if (cancel) {
                group.upstream.flag = std::make_shared<std::atomic_bool>(false);
                group.settings.execution.cancellationFlag = group.upstream.flag;
                group.upstream.cancelAfter = after;
            } else
                group.upstream.failAfter = after;
            bool refused{};
            try {
                refused = !replaceIntentForecastPair(
                    cache, {0, 1}, first, second, group.settings, group.result);
            } catch (const std::bad_alloc&) {
                refused = true;
            }
            require(refused, "allocation/cancellation refuses before exchanging payloads");
            old.unchanged(cache);
        }
    {
        Group control;
        require(improveStoppingPair(control.cache, {0, 1}, control.settings, control.result)
                    && control.cache.commands[0] != Vec3{},
                "the same optional policy improves the unconstrained control");
    }
    for (bool shared : {false, true}) {
        auto budget = std::make_shared<RetainedMemoryBudget>(1024U * 1024U);
        Group group({1, 0, 0}, 1, -1, shared ? budget : nullptr);
        auto& cache = group.cache;
        const auto used = shared ? budget->used() : cache.local.used();
        auto& ledger = shared ? *budget : cache.local;
        auto occupied = ledger.tryReserve(ledger.maximum() - used);
        require(occupied.has_value(),
                "saturate the actual owning ledger after ordinary completion");
        Saved old(cache);
        require(improveStoppingPair(cache, {0, 1}, group.settings, group.result),
                "optional local/shared allocation failure preserves the complete group");
        old.unchanged(cache);
        occupied.reset();
        require((shared ? budget->used() : cache.local.used()) == used,
                "failed optional snapshot releases every temporary credit");
    }
}
void fixedWitnessDoesNotAbandonLaterPairs() {
    Group group;
    auto& cache = group.cache;
    auto& fixed = cache.actors[0];
    const double end = fixed.points.back().seconds;
    fixed.capture.reset();
    fixed.plan.reset();
    fixed.observation.preferred = {};
    fixed.states.resize(1);
    fixed.points.resize(2);
    fixed.points[1] = {fixed.points.front().position, end};
    sealIntentBounds(fixed);
    Saved old(cache);
    group.result.status = AvoidanceIntentStatus::conflict;
    require(improveStoppingPair(cache, {0, 1}, group.settings, group.result),
            "a fixed-participant witness skips without abandoning the complete group");
    old.unchanged(cache);
    require(improveStoppingPair(cache, {1, 2}, group.settings, group.result)
                && cache.commands[1] != Vec3{},
            "a later movable pair still receives its improvement opportunity");
    const auto completed = successfulIntentForecast(group.result);
    require(completed.status == AvoidanceIntentStatus::success && completed.agent == 0
                && completed.otherAgent == 0,
            "an optional refusal cannot leak into the complete group's verdict");
}
void malformedInputs() {
    for (int fault = 0; fault < 8; ++fault) {
        Group group;
        auto& cache = group.cache;
        IntentForecast first(fault == 6 ? static_cast<std::pmr::memory_resource*>(&group.upstream)
                                        : static_cast<std::pmr::memory_resource*>(&cache.resource));
        IntentForecast second(&cache.resource);
        group.trial(first, 0, group.command);
        group.trial(second, 1, group.command);
        IntentForecastPair pair{0, 1};
        if (fault == 0)
            pair.second = pair.first;
        if (fault == 1)
            pair.second = cache.actors.size();
        if (fault == 2)
            ++first.revision;
        if (fault == 3)
            first.observation.state.up = -first.observation.state.up;
        if (fault == 4)
            first.states.pop_back();
        if (fault == 5)
            first.observation.radius *= 2;
        Saved old(cache);
        require(!replaceIntentForecastPair(cache,
                                           pair,
                                           fault == 7 ? cache.actors[0] : first,
                                           second,
                                           group.settings,
                                           group.result)
                    && group.result.status == AvoidanceIntentStatus::invalidInput,
                "reject mismatched transaction input");
        old.unchanged(cache);
    }
}
void verifySubgroupReplacement(
    std::size_t count, std::size_t replaced, Vec3 axis, float scale, bool reverse) {
    Group group(axis, scale, -1, {}, count);
    auto& cache = group.cache;
    std::pmr::vector<IntentForecast> trials(&cache.resource);
    trials.reserve(replaced);
    std::vector<IntentForecastReplacement> entries;
    std::vector<Vec3> velocities;
    Saved old(cache);
    for (std::size_t i = 0; i < replaced; ++i) {
        const auto slot = reverse ? count - 1 - i : i;
        auto& trial = trials.emplace_back(&cache.resource);
        group.trial(trial, slot, group.command);
        entries.push_back({slot, &trial});
        velocities.push_back(trial.states[1].velocity);
    }
    require(replaceIntentForecasts(cache, entries, group.settings, group.result),
            "ordered singleton/subgroup/full-group replacement is certified");
    for (std::size_t i = 0; i < entries.size(); ++i) {
        const auto& actor = cache.actors[entries[i].slot];
        require(cache.commands[actor.observation.index] == velocities[i]
                    && actor.states[1].velocity == velocities[i],
                "every selected command matches its complete native trial");
    }
    for (std::size_t i = 0; i < count; ++i) {
        const bool selected =
            std::ranges::any_of(entries, [i](const auto& entry) { return entry.slot == i; });
        const auto& actor = cache.actors[i];
        if (!selected)
            require(actor.points.data() == old.addresses[i]
                        && actor.points.size() == old.points[i].size()
                        && cache.commands[i] == old.commands[i]
                        && actor.points.back().seconds >= old.points[i].back().seconds,
                    "untouched holds/commands keep storage and extend only in "
                    "time");
        require(actor.id == i + 1 && actor.revision == 1 && actor.observation.index == i,
                "transaction preserves immutable slot identities");
        for (std::size_t j = 0; j < i; ++j)
            require(certifyIntentPair(
                        actor, cache.actors[j], cache.timeStep, group.settings, group.result),
                    "the complete result retains every continuous pair "
                    "certificate");
    }
}
void subgroupSuccesses() {
    std::size_t cases{};
    for (std::size_t count : {4U, 7U})
        for (const auto replaced : std::array<std::size_t, 3>{1, 3, count})
            for (auto axis : {Vec3{1, 0, 0}, Vec3{0, -1, 0}, Vec3{0, 0, 1}})
                for (float scale : {.25F, 4.F})
                    for (bool reverse : {false, true}) {
                        verifySubgroupReplacement(count, replaced, axis, scale, reverse);
                        ++cases;
                    }
    require(cases == 72, "all subgroup sizes, scales, axes and orders are exercised");
}
void subgroupGrowthBoundaries() {
    for (bool cancel : {false, true})
        for (std::size_t after : {0U, 1U, 2U}) {
            Group group({1, 0, 0}, 1, -1, {}, 4);
            auto& cache = group.cache;
            std::array<IntentForecast, 3> trials{IntentForecast(&cache.resource),
                                                 IntentForecast(&cache.resource),
                                                 IntentForecast(&cache.resource)};
            std::array<IntentForecastReplacement, 3> entries{};
            for (std::size_t i = 0; i < trials.size(); ++i) {
                group.trial(trials[i], i, group.command);
                forceGrowth(trials[i], cache.timeStep);
                entries[i] = {i, &trials[i]};
            }
            Saved old(cache);
            group.upstream.calls = 0;
            if (cancel) {
                group.upstream.flag = std::make_shared<std::atomic_bool>(false);
                group.settings.execution.cancellationFlag = group.upstream.flag;
                group.upstream.cancelAfter = after;
            } else
                group.upstream.failAfter = after;
            bool refused{};
            try {
                refused = !replaceIntentForecasts(cache, entries, group.settings, group.result);
            } catch (const std::bad_alloc&) {
                refused = true;
            }
            require(refused && group.upstream.calls >= after + 1,
                    "first/second/third hold allocation or cancellation precedes all exchanges");
            old.unchanged(cache);
        }
}
void verifyMalformedSubgroupRequest(int fault) {
    Group group({1, 0, 0}, 1, -1, {}, 4);
    auto& cache = group.cache;
    std::array<IntentForecast, 3> trials{
        IntentForecast(&cache.resource),
        IntentForecast(&cache.resource),
        IntentForecast(fault == 11 ? static_cast<std::pmr::memory_resource*>(&group.upstream)
                                   : static_cast<std::pmr::memory_resource*>(&cache.resource))};
    std::array<IntentForecastReplacement, 3> entries{};
    for (std::size_t i = 0; i < trials.size(); ++i) {
        group.trial(trials[i], i, group.command);
        entries[i] = {i, &trials[i]};
    }
    if (fault == 0)
        entries[2].slot = entries[0].slot;
    if (fault == 1)
        entries[2].trial = entries[0].trial;
    if (fault == 2)
        entries[2].trial = nullptr;
    if (fault == 3)
        entries[2].slot = cache.actors.size();
    if (fault == 4)
        ++trials[2].revision;
    if (fault == 5)
        entries[2].trial = &cache.actors[2];
    if (fault == 6)
        cache.actors.back().points.pop_back();
    if (fault == 7)
        trials[2].observation.state.up = -trials[2].observation.state.up;
    if (fault == 8)
        trials[2].states.pop_back();
    if (fault == 9)
        trials[2].observation.radius *= 2;
    Saved old(cache);
    require(!replaceIntentForecasts(cache,
                                    fault == 10
                                        ? std::span<const IntentForecastReplacement>{}
                                        : std::span<const IntentForecastReplacement>{entries},
                                    group.settings,
                                    group.result)
                && group.result.status == AvoidanceIntentStatus::invalidInput,
            "invalid later subgroup entry or incomplete group never publishes a prefix");
    old.unchanged(cache);
}
void subgroupRefusals() {
    for (int fault = 0; fault < 12; ++fault)
        verifyMalformedSubgroupRequest(fault);
    for (int near : {2, 3}) {
        Group group({1, 0, 0}, 1, near, {}, 4);
        auto& cache = group.cache;
        std::array<IntentForecast, 3> trials{IntentForecast(&cache.resource),
                                             IntentForecast(&cache.resource),
                                             IntentForecast(&cache.resource)};
        std::array<IntentForecastReplacement, 3> entries{};
        for (std::size_t i = 0; i < trials.size(); ++i) {
            group.trial(trials[i], i, near == 2 && i == 2 ? -group.command : group.command);
            entries[i] = {i, &trials[i]};
        }
        Saved old(cache);
        require(!replaceIntentForecasts(cache, entries, group.settings, group.result)
                    && group.result.status == AvoidanceIntentStatus::conflict,
                "third-trial or untouched-body collision refuses the complete transaction");
        old.unchanged(cache);
    }
}
void subgroupWorkBoundary() {
    for (bool cancelled : {false, true}) {
        Group group({1, 0, 0}, 1, -1, {}, 4);
        auto& cache = group.cache;
        std::array<IntentForecast, 3> trials{IntentForecast(&cache.resource),
                                             IntentForecast(&cache.resource),
                                             IntentForecast(&cache.resource)};
        std::array<IntentForecastReplacement, 3> entries{};
        for (std::size_t i = 0; i < trials.size(); ++i) {
            group.trial(trials[i], i, group.command);
            entries[i] = {i, &trials[i]};
        }
        Saved old(cache);
        const auto before = group.result.pairChecks;
        if (cancelled)
            group.settings.execution.cancellationFlag = std::make_shared<std::atomic_bool>(true);
        else
            group.settings.maximumPairChecks = before + 2;
        require(!replaceIntentForecasts(cache, entries, group.settings, group.result)
                    && group.result.status
                           == (cancelled ? AvoidanceIntentStatus::interrupted
                                         : AvoidanceIntentStatus::budgetExhausted),
                "subgroup transaction retains shared work and interruption limits");
        require(group.result.pairChecks == (cancelled ? before : group.settings.maximumPairChecks),
                "failed transaction neither resets nor refunds cumulative certificate work");
        old.unchanged(cache);
    }
}
void subgroupSharedLedgerBoundary() {
    for (bool shared : {false, true}) {
        auto budget = std::make_shared<RetainedMemoryBudget>(1024U * 1024U);
        Group group({1, 0, 0}, 1, -1, shared ? budget : nullptr, 4);
        auto& cache = group.cache;
        std::array<IntentForecast, 3> trials{IntentForecast(&cache.resource),
                                             IntentForecast(&cache.resource),
                                             IntentForecast(&cache.resource)};
        std::array<IntentForecastReplacement, 3> entries{};
        for (std::size_t i = 0; i < trials.size(); ++i) {
            group.trial(trials[i], i, group.command);
            forceGrowth(trials[i], cache.timeStep);
            entries[i] = {i, &trials[i]};
        }
        auto& ledger = shared ? *budget : cache.local;
        const auto used = ledger.used();
        auto occupied = ledger.tryReserve(ledger.maximum() - used);
        require(occupied.has_value(),
                "saturate the actual subgroup ledger after trial preparation");
        Saved old(cache);
        bool refused{};
        try {
            refused = !replaceIntentForecasts(cache, entries, group.settings, group.result);
        } catch (const std::bad_alloc&) {
            refused = true;
        }
        require(refused, "direct subgroup replacement cannot bypass local/shared memory caps");
        old.unchanged(cache);
        occupied.reset();
        require(ledger.used() == used, "refused hold growth retains no additional credit");
    }
}
void captureForecastInput(IntentForecast& actor,
                          Fixture& fixture,
                          MotionIntentCache& cache,
                          bool braking) {
    for (int i = 0; i < 3; ++i)
        require(
            fixture.controller.update(fixture.runtime.agents[0].state, fixture.runtime.timeStep())
                .valid,
            "initialize a real source progress checkpoint");
    fixture.controller.braking(braking);
    actor.id = actor.revision = 1;
    actor.plan = fixture.controller.motionPlan()->sharedPath();
    actor.observation = fixture.runtime.agents[0];
    require(captureIntentController(actor, cache, fixture.controller), "source capture");
}
void requireForecastInput(const IntentForecast& actor,
                          bool braking,
                          const NavigationProgressSnapshot& before) {
    const auto after = actor.capture->progress();
    require(actor.capture->isBraking() == braking && before.status == after.status
                && before.secondsWithoutProgress == after.secondsWithoutProgress
                && before.referenceRemainingDistance == after.referenceRemainingDistance
                && before.pathPointIndex == after.pathPointIndex,
            "complete, refused and exceptional forecasts preserve input tracking/mode");
}
void forecastPreservesControllerInput() {
    for (bool stopping : {false, true})
        for (bool braking : {false, true})
            for (bool cancelled : {false, true}) {
                Fixture fixture;
                AvoidanceIntentSettings settings;
                if (cancelled)
                    settings.execution.cancellationFlag = std::make_shared<std::atomic_bool>(true);
                MotionIntentCache cache(settings, fixture.runtime.timeStep());
                IntentForecast actor(&cache.resource);
                captureForecastInput(actor, fixture, cache, braking);
                IntentForecast control(&cache.resource);
                require(captureIntentController(control, cache, *actor.capture),
                        "unchanged continuation reference");
                const auto before = actor.capture->progress();
                AvoidanceIntentResult result;
                const bool complete = forecastIntentActor(
                    actor, &fixture.controller, cache, settings, result, stopping, Vec3{});
                require(complete != cancelled, "complete or explicitly interrupted rollout");
                requireForecastInput(actor, braking, before);
                const auto expected =
                    control.capture->update(actor.observation.state, fixture.runtime.timeStep());
                const auto actual =
                    actor.capture->update(actor.observation.state, fixture.runtime.timeStep());
                require(actual.valid == expected.valid && actual.target == expected.target
                            && actual.desiredVelocity == expected.desiredVelocity
                            && actual.remainingDistance == expected.remainingDistance
                            && actual.pathPointIndex == expected.pathPointIndex
                            && actual.reachedPathEnd == expected.reachedPathEnd,
                        "the next command preserves the input route cursor and tracking");
            }
}
void forecastAllocationFailurePreservesInput() {
    for (bool stopping : {false, true})
        for (bool braking : {false, true})
            for (std::size_t capacity : {1U, 2U}) {
                FaultResource upstream;
                DefaultResource resource(upstream);
                Fixture fixture;
                AvoidanceIntentSettings settings;
                MotionIntentCache cache(settings, fixture.runtime.timeStep());
                IntentForecast actor(&cache.resource);
                captureForecastInput(actor, fixture, cache, braking);
                // Fail inside rollout: after its mode change or after update().
                // Initial buffers/capture were already admitted before the fault.
                actor.points.reserve(capacity);
                actor.states.reserve(capacity);
                const auto before = actor.capture->progress();
                const auto used = cache.local.used();
                upstream.failAfter = upstream.calls;
                bool threw{};
                AvoidanceIntentResult result;
                try {
                    (void)forecastIntentActor(
                        actor, &fixture.controller, cache, settings, result, stopping, Vec3{});
                } catch (const std::bad_alloc&) {
                    threw = true;
                }
                upstream.failAfter.reset();
                require(threw, "allocation fault occurs inside mutable rollout");
                requireForecastInput(actor, braking, before);
                require(cache.local.used() == used, "failed growth retains no additional credit");
            }
}
} // namespace
int main() {
    try {
        successesAndContinuousRefusals();
        allocationAndCancellationBoundaries();
        malformedInputs();
        subgroupSuccesses();
        subgroupGrowthBoundaries();
        subgroupRefusals();
        subgroupWorkBoundary();
        subgroupSharedLedgerBoundary();
        fixedWitnessDoesNotAbandonLaterPairs();
        forecastPreservesControllerInput();
        forecastAllocationFailurePreservesInput();
        std::cout << "intent forecast pair transaction contracts passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
