// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/motion/steering_program.h>
#include "support/tracking_resource.h"
#include <array>
#include <cmath>
#include <cstdio>
#include <functional>
#include <limits>
#include <stdexcept>
#include <tuple>

namespace {
using namespace rgn;
using rgn_tests::TrackingResource;
constexpr SteeringProgramLimits limits{3, 65536};
constexpr SteeringCondition supported{SteeringSupportCondition::present, {}};
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
struct Fixture {
    TrackingResource memory;
    WorkBudget work{100000};
    SteeringRegistry registry;
    MovementState body{{}, {}, MovementSupport{1}, 0};
    SteeringSettings settings{10, 100, 0, 1, 4, 4096};
    SteeringRecipe recipe(std::string_view key = steeringAlgorithms::seek) {
        auto result = SteeringRecipeBuilder({256, 65536}, work, memory).linear(key).build(registry);
        require(bool(result.recipe), "fixture recipe");
        return *result.recipe;
    }
    SteeringGuards guards(bool two = false) {
        SteeringGuardBuilder builder({2, 8, 4, 65536}, work, memory);
        builder.test(supported);
        if (two)
            builder.test({SteeringSupportCondition::any, 2});
        auto result = builder.build();
        require(bool(result.guards), "fixture guards");
        return *result.guards;
    }
    SteeringProgram program() {
        auto made = SteeringProgramBuilder(guards(true), limits, work, memory)
                        .when(recipe())
                        .when(recipe(steeringAlgorithms::arrive))
                        .otherwise(recipe(steeringAlgorithms::seek))
                        .build();
        require(bool(made.program), "fixture program");
        return *made.program;
    }
};
void composition() {
    Fixture f;
    const auto program = f.program();
    const std::array<SteeringComposition, 3> inputs{SteeringComposition{.target = {{9, 0, 0}}},
                                                    SteeringComposition{.target = {{0, 0, 9}}},
                                                    SteeringComposition{.target = {{-9, 0, 0}}}};
    for (const auto [ground, speed, branch] :
         {std::tuple{true, 0., 0u}, {false, 2., 1u}, {false, 2.01, 2u}}) {
        f.body.support = ground ? std::optional{MovementSupport{1}} : std::nullopt;
        f.body.velocity = {speed, 0, 0};
        const auto allocations = f.memory.allocations;
        auto binding = program.bind(inputs, f.body, f.work);
        require(binding.status == SteeringStatus::ready && binding.composition
                    && binding.branch == branch && f.memory.allocations == allocations,
                "first matching branch, inclusive threshold and explicit fallback; no allocation");
        auto expected = inputs[branch];
        expected.linear = branch == 1 ? steeringAlgorithms::arrive : steeringAlgorithms::seek;
        auto reference = f.registry.compose(expected, f.body, .25, f.settings, f.work, f.memory);
        auto result = f.registry.compose(
            binding.composition->view(), f.body, .25, f.settings, f.work, f.memory);
        require(result.status == SteeringStatus::ready && result.velocity == reference.velocity,
                "ordered owned recipes use the same real native calculations");
    }
    auto empty = SteeringGuardBuilder({0, 0, 0, 4096}, f.work, f.memory).build();
    require(bool(empty.guards), "empty guard forest supports unconditional fallback");
    auto fallback = SteeringProgramBuilder(*empty.guards, {1, 4096}, f.work, f.memory)
                        .otherwise(f.recipe())
                        .build();
    auto bound = fallback.program->bind(std::span(inputs).first(1), f.body, f.work);
    require(bound.branch == 0 && bound.composition, "fallback is explicit even without conditions");
}
void conditions() {
    Fixture f;
    auto guard = SteeringGuardBuilder({1, 8, 4, 65536}, f.work, f.memory)
                     .all()
                     .test(supported)
                     .negate()
                     .test({SteeringSupportCondition::any, .5})
                     .end()
                     .end()
                     .build();
    auto facing = SteeringRecipeBuilder({256, 65536}, f.work, f.memory)
                      .linear(steeringAlgorithms::seek)
                      .facing(steeringAlgorithms::faceTarget)
                      .build(f.registry);
    auto made = SteeringProgramBuilder(*guard.guards, limits, f.work, f.memory)
                    .when(*facing.recipe)
                    .otherwise(f.recipe())
                    .build();
    std::array<SteeringComposition, 2> inputs{SteeringComposition{},
                                              SteeringComposition{.target = {{2, 0, 0}}}};
    auto inactive = made.program->bind(inputs, f.body, f.work);
    require(inactive.branch == 1 && inactive.composition,
            "unselected missing facing data is not read or validated");
    f.body.velocity.x = 1;
    auto missing = made.program->bind(inputs, f.body, f.work);
    require(missing.branch == 0 && !missing.composition
                && missing.status == SteeringStatus::missingFacingObservation,
            "selected missing capability refuses, without trying explicit fallback");
    inputs[0].facing = SteeringFacingRequest{};
    auto binding = made.program->bind(inputs, f.body, f.work);
    require(binding.composition.has_value(), "binding owns records, not a physical certificate");
    auto actual =
        f.registry.compose(binding.composition->view(), f.body, .25, f.settings, f.work, f.memory);
    require(actual.status != SteeringStatus::ready,
            "registry still checks facing settings and observation after selection");
    inputs[0].linear = steeringAlgorithms::arrive;
    require(made.program->bind(inputs, f.body, f.work).status == SteeringStatus::invalidInput,
            "dynamic input cannot replace a selected recipe key");
    f.body.velocity.x = std::numeric_limits<double>::infinity();
    auto invalid = made.program->bind(inputs, f.body, f.work);
    require(invalid.status == SteeringStatus::invalidInput && !invalid.branch,
            "unknown observation never means a false guard");
    require(made.program->bind(std::span(inputs).first(1), f.body, f.work).status
                == SteeringStatus::invalidInput,
            "entire input table shape is mandatory");
    auto recipe = f.recipe();
    const auto guards = f.guards();
    require(
        !SteeringProgramBuilder(guards, limits, f.work, f.memory).otherwise(recipe).build().program,
        "fallback cannot precede conditional recipes");
    require(!SteeringProgramBuilder(guards, limits, f.work, f.memory).when(recipe).build().program,
            "missing fallback never publishes");
    require(!SteeringProgramBuilder(guards, limits, f.work, f.memory)
                 .when(recipe)
                 .when(recipe)
                 .otherwise(recipe)
                 .build()
                 .program,
            "extra condition recipe refuses");
    require(!SteeringProgramBuilder(guards, limits, f.work, f.memory)
                 .when(recipe)
                 .otherwise(recipe)
                 .otherwise(recipe)
                 .build()
                 .program,
            "fallback is unique");
    auto movedRecipe = std::move(recipe);
    require(!SteeringProgramBuilder(guards, limits, f.work, f.memory).when(recipe).build().program,
            "moved-from recipe is refused at acquisition");
    auto source = f.guards();
    auto movedGuards = std::move(source);
    require(!SteeringProgramBuilder(source, limits, f.work, f.memory).build().program,
            "moved-from guards never become an unconditional program");
}
void ownership() {
    TrackingResource memory;
    std::optional<SteeringProgram> retained;
    {
        WorkBudget setup{10000};
        SteeringRegistry registry;
        auto guard = SteeringGuardBuilder({1, 1, 1, 4096}, setup, memory).test(supported).build();
        auto recipe = SteeringRecipeBuilder({128, 4096}, setup, memory)
                          .linear(std::string(steeringAlgorithms::pursue))
                          .build(registry);
        SteeringProgramBuilder builder(*guard.guards, limits, setup, memory);
        builder.when(*recipe.recipe).otherwise(*recipe.recipe);
        guard.guards.reset();
        recipe.recipe.reset();
        auto result = builder.build();
        require(result.program.has_value(),
                "setter acquisitions survive source closure before terminal");
        retained = std::move(result.program);
        require(!builder.build().program, "terminal seals once without changing published data");
    }
    MovementState body{{}, {}, MovementSupport{1}, 0};
    WorkBudget work{1000};
    std::optional<BoundSteeringComposition> snapshot;
    {
        SteeringTargetMotion motion{{1, 2, 3}, {1, 1}, {2, 1}, 2, 3};
        std::array<SteeringComposition, 2> inputs{
            SteeringComposition{.target = {{9, 0, 0}, &motion}}, SteeringComposition{}};
        auto bound = retained->bind(inputs, body, work);
        require(bound.composition && bound.branch == 0,
                "retained program accepts new observations");
        snapshot = std::move(bound.composition);
        motion.velocity = {};
        auto fresh = retained->bind(inputs, body, work);
        require(fresh.composition->view().target.motion->velocity == Vec3{}
                    && snapshot->view().target.motion->velocity == Vec3{1, 2, 3},
                "each bind owns an independent fresh record");
    }
    auto copy = *retained;
    auto moved = std::optional{std::move(copy)};
    require(!copy.guards() && !copy.choice(0) && !copy.bind({}, body, work).composition,
            "moved-from program safely refuses and has empty inspections");
    auto inspectedRecipe = moved->choice(0);
    auto inspectedGuards = std::move(*moved).guards();
    require(inspectedGuards && inspectedGuards->conditions() == 1 && !retained->choice(2),
            "inspections own inherited handles and bound-check indices");
    retained.reset();
    moved.reset();
    require(snapshot->view().target.motion->velocity == Vec3{1, 2, 3},
            "bound snapshot survives inputs, source owners and program");
    inspectedRecipe.reset();
    inspectedGuards.reset();
    snapshot.reset();
    require(memory.live == 0, "last owners release all program, guard and recipe bytes");
}
struct CallbackResource final : std::pmr::memory_resource {
    TrackingResource tracked;
    std::function<void()> callback;
    bool armed{};
    void* do_allocate(std::size_t bytes, std::size_t alignment) override {
        if (armed) {
            armed = false;
            callback();
        }
        return tracked.allocate(bytes, alignment);
    }
    void do_deallocate(void* pointer, std::size_t bytes, std::size_t alignment) override {
        tracked.deallocate(pointer, bytes, alignment);
    }
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this == &other;
    }
};
void resources() {
    Fixture f;
    const auto guards = f.guards();
    const auto recipe = f.recipe();
    const auto create = [&](std::pmr::memory_resource& memory,
                            WorkBudget& work,
                            SteeringProgramLimits cap = limits) {
        return SteeringProgramBuilder(guards, cap, work, memory)
            .when(recipe)
            .otherwise(recipe)
            .build();
    };
    TrackingResource measured;
    WorkBudget setup{1000};
    auto normal = create(measured, setup);
    require(normal.program && normal.statistics.work == setup.used(), "account all setup credits");
    const auto peak = normal.statistics.peakBytes;
    const auto calls = measured.allocations;
    WorkBudget exact{setup.used()};
    require(create(f.memory, exact, {2, peak}).program.has_value(), "exact work and PMR peak fit");
    WorkBudget shortWork{setup.used() - 1};
    require(create(f.memory, shortWork).status == SteeringStatus::workLimit,
            "one fewer setup credit refuses publication");
    require(create(f.memory, f.work, {2, peak - 1}).status == SteeringStatus::memoryLimit,
            "one fewer peak byte refuses without hidden budget growth");
    require(create(f.memory, f.work, {1, 65536}).status == SteeringStatus::termLimit,
            "choice quota counts fallback");
    for (std::size_t failure = 0; failure < calls; ++failure) {
        TrackingResource failing;
        failing.successfulLimit = failure;
        {
            WorkBudget work{1000};
            auto refused = create(failing, work);
            require(refused.status == SteeringStatus::allocationFailure && !refused.program,
                    "every upstream allocation can fail atomically");
        }
        require(failing.live == 0, "allocation failure releases every program-owned byte");
    }
    for (const bool throws : {false, true}) {
        CallbackResource memory;
        {
            WorkBudget work{1000};
            SteeringProgramBuilder builder(guards, limits, work, memory);
            memory.callback = [&] {
                builder.otherwise(recipe);
                if (throws)
                    throw std::runtime_error("upstream failure after reentrance");
            };
            memory.armed = true;
            auto refused = builder.when(recipe).otherwise(recipe).build();
            require(refused.status == SteeringStatus::invalidInput && !refused.program,
                    "reentrance seals first fault, even if upstream subsequently throws");
        }
        require(memory.tracked.live == 0, "reentrant fault leaves no retained bytes");
    }
    CallbackResource throwing;
    throwing.callback = [] { throw std::runtime_error("upstream failure"); };
    throwing.armed = true;
    require(create(throwing, f.work).status == SteeringStatus::callbackFailure,
            "non-allocation exception has an explicit status");
    const std::array<SteeringComposition, 2> inputs{SteeringComposition{.target = {{9, 0, 0}}},
                                                    SteeringComposition{}};
    WorkBudget bindWork{100};
    auto binding = normal.program->bind(inputs, f.body, bindWork);
    const auto bindCost = binding.work;
    WorkBudget exactBind{bindCost};
    require(normal.program->bind(inputs, f.body, exactBind).composition.has_value(),
            "exact runtime credits fit");
    WorkBudget shortBind{bindCost - 1};
    auto refused = normal.program->bind(inputs, f.body, shortBind);
    require(refused.status == SteeringStatus::workLimit && !refused.composition
                && refused.branch == 0 && refused.work == shortBind.used(),
            "selected binding reports its branch and cumulative debit on work refusal");
    measured.refuse = true;
    f.memory.refuse = true;
    require(normal.program->bind(inputs, f.body, f.work).composition.has_value(),
            "runtime binding requires no allocation in either inherited or program upstream");
    std::printf("program setup work=%llu resident=%zu peak=%zu allocations=%zu bind work=%llu\n",
                static_cast<unsigned long long>(normal.statistics.work),
                normal.statistics.residentBytes,
                peak,
                calls,
                static_cast<unsigned long long>(bindCost));
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc == 2, "choose one contract category");
        const std::string_view category(argv[1]);
        if (category == "composition")
            composition();
        else if (category == "conditions")
            conditions();
        else if (category == "ownership")
            ownership();
        else if (category == "resources")
            resources();
        else
            throw std::runtime_error("unknown category");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
