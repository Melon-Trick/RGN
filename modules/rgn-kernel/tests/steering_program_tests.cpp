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
struct ObservationSource final : SteeringObservationSource {
    std::function<SteeringRecipeBinding(std::size_t, const SteeringRecipe&, WorkBudget&)> callback;
    std::size_t calls{};
    SteeringRecipeBinding
    acquire(std::size_t branch, const SteeringRecipe& recipe, WorkBudget& work) override {
        ++calls;
        return callback(branch, recipe, work);
    }
};

constexpr SteeringEpoch decisionEpoch{{23, 2}, 4};
constexpr SteeringCondition nearby{.maximumTargetDistance = 5};

SteeringProgram distanceProgram(Fixture& f) {
    auto guards = SteeringGuardBuilder({1, 1, 1, 4096}, f.work, f.memory).test(nearby).build();
    require(bool(guards.guards), "distance guard builds");
    auto made = SteeringProgramBuilder(*guards.guards, limits, f.work, f.memory)
                    .when(f.recipe(steeringAlgorithms::arrive))
                    .otherwise(f.recipe())
                    .build();
    require(bool(made.program), "distance program builds");
    return *made.program;
}

void distanceSelection() {
    Fixture f;
    f.body.position = {64, -32, 16};
    const auto program = distanceProgram(f);
    const std::array<SteeringComposition, 2> inputs{SteeringComposition{.target = {{2, 0, 0}}},
                                                    SteeringComposition{.target = {{-2, 0, 0}}}};
    ObservationSource source;
    std::size_t expected{};
    source.callback = [&](std::size_t branch, const SteeringRecipe& recipe, WorkBudget& work) {
        require(branch == expected, "only the distance-selected branch acquires input");
        return recipe.bind(inputs[branch], work);
    };
    for (const auto& [offset, branch] : std::array{
             std::pair{Vec3{0, 3, 4}, 0u}, std::pair{Vec3{1, 3, 4}, 1u}, std::pair{Vec3{}, 0u}}) {
        expected = branch;
        const SteeringGuardTarget target{f.body.position + offset, decisionEpoch};
        const auto table = program.bind(inputs, f.body, f.work, {target, decisionEpoch});
        const auto query =
            program.bind(SteeringProgramQuery{2, source, target}, f.body, f.work, decisionEpoch);
        require(table.branch == branch && query.branch == table.branch && query.composition
                    && table.composition
                    && table.composition->view().target.position
                           == query.composition->view().target.position,
                "closed distance bound works on translated positions, for both request forms");
    }
    require(source.calls == 3, "one acquisition for each successful selection");
}

void distanceRefusals() {
    Fixture f;
    const auto program = distanceProgram(f);
    ObservationSource source;
    const auto reject = [&](std::optional<SteeringGuardTarget> target,
                            std::optional<SteeringEpoch> epoch,
                            SteeringStatus status) {
        const auto result =
            program.bind(SteeringProgramQuery{2, source, target}, f.body, f.work, epoch);
        require(result.status == status && !result.branch && !result.composition && !source.calls,
                "invalid distance observation cannot select a recipe or its fallback");
    };
    reject({}, decisionEpoch, SteeringStatus::invalidInput);
    reject(SteeringGuardTarget{{}, decisionEpoch}, {}, SteeringStatus::invalidInput);
    reject(SteeringGuardTarget{{}, {decisionEpoch.frame, 3}},
           decisionEpoch,
           SteeringStatus::staleTarget);
    reject(SteeringGuardTarget{{}, {{23, 1}, 4}}, decisionEpoch, SteeringStatus::staleTarget);
    const auto nan = std::numeric_limits<double>::quiet_NaN();
    reject(SteeringGuardTarget{{nan, 0, 0}, decisionEpoch},
           decisionEpoch,
           SteeringStatus::invalidInput);
    const auto huge = std::numeric_limits<double>::max();
    f.body.position.x = -huge;
    reject(SteeringGuardTarget{{huge, 0, 0}, decisionEpoch},
           decisionEpoch,
           SteeringStatus::numericRange);
    const auto invalid = SteeringGuardBuilder({1, 1, 1, 4096}, f.work, f.memory)
                             .test({.maximumTargetDistance = -1})
                             .build();
    require(invalid.status == SteeringStatus::invalidInput && !invalid.guards,
            "negative distance is refused while building guards");
}

void distanceResources() {
    Fixture f;
    const auto guarded = SteeringGuardBuilder({1, 3, 2, 4096}, f.work, f.memory)
                             .all()
                             .test({.maximumTargetDistance = 8})
                             .test(nearby)
                             .end()
                             .build();
    require(bool(guarded.guards), "nested distance guard builds");
    const SteeringGuardObservation observation{SteeringGuardTarget{{5, 0, 0}, decisionEpoch},
                                               decisionEpoch};
    f.memory.refuse = true;
    WorkBudget exact{7}, shortBudget{6};
    const auto choose = [&](WorkBudget& work) {
        return selectSteeringBranch(guarded.guards->view(), 1, 1, f.body, work, observation);
    };
    require(choose(exact).branch == 0 && exact.used() == 7,
            "three validated and visited nodes reuse a single distance calculation");
    const auto scarce = choose(shortBudget);
    require(scarce.status == SteeringStatus::workLimit && !scarce.branch,
            "distance debit is included in the caller's work limit");
    const std::array flat{supported, nearby};
    WorkBudget skipped{2};
    require(selectSteeringBranch(flat, flat.size(), f.body, skipped).branch == 0
                && skipped.used() == flat.size(),
            "an inactive branch validates its threshold but requires no observation or work");
    const std::array negated{SteeringGuardNode{SteeringGuardKind::negate, 0, 2},
                             SteeringGuardNode{SteeringGuardKind::predicate, 0, 2, nearby}};
    const auto unknown = selectSteeringBranch({negated, 2, 2}, 1, 1, f.body, f.work);
    require(unknown.status == SteeringStatus::invalidInput && !unknown.branch,
            "a negation cannot convert a missing observation into a true guard");
}

void queryOrder() {
    Fixture f;
    const auto program = f.program();
    ObservationSource source;
    const std::array<SteeringComposition, 3> inputs{SteeringComposition{.target = {{9, 0, 0}}},
                                                    SteeringComposition{.target = {{0, 0, 9}}},
                                                    SteeringComposition{.target = {{-9, 0, 0}}}};
    for (const auto [ground, speed, expected] :
         {std::tuple{true, 0., 0u}, {false, 2., 1u}, {false, 2.01, 2u}}) {
        f.body.support = ground ? std::optional{MovementSupport{1}} : std::nullopt;
        f.body.velocity = {speed, 0, 0};
        source.callback = [&](std::size_t branch, const SteeringRecipe& recipe, WorkBudget& work) {
            require(branch == expected, "inactive branch observations must never be requested");
            return recipe.bind(inputs[branch], work);
        };
        const auto calls = source.calls;
        const auto allocations = f.memory.allocations;
        auto table = program.bind(inputs, f.body, f.work);
        auto queried = program.bind(SteeringProgramQuery{inputs.size(), source}, f.body, f.work);
        require(
            queried.composition && queried.branch == expected && source.calls == calls + 1
                && queried.work == table.work + 1 && f.memory.allocations == allocations,
            "one canonical selection and one charged acquisition, no snapshot table allocation");
        auto reference = f.registry.compose(
            table.composition->view(), f.body, .25, f.settings, f.work, f.memory);
        auto result = f.registry.compose(
            queried.composition->view(), f.body, .25, f.settings, f.work, f.memory);
        require(result.status == SteeringStatus::ready && result.velocity == reference.velocity,
                "query and table use the same selected recipe and real calculation");
    }
    require(program.bind(SteeringProgramQuery{2, source}, f.body, f.work).status
                    == SteeringStatus::invalidInput
                && source.calls == 3,
            "wrong declared cardinality never invokes acquisition");
    f.body.position.x = std::numeric_limits<double>::quiet_NaN();
    auto invalid = program.bind(SteeringProgramQuery{3, source}, f.body, f.work);
    require(invalid.status == SteeringStatus::invalidInput && !invalid.branch && source.calls == 3,
            "invalid agent observation never becomes a false branch or host callback");
}
void queryValidity() {
    Fixture f;
    const auto program = f.program();
    ObservationSource source;
    const SteeringProgramQuery query{3, source};
    const auto foreign = f.recipe();
    source.callback = [&](std::size_t, const SteeringRecipe&, WorkBudget& work) {
        return foreign.bind(SteeringComposition{}, work);
    };
    auto invalid = program.bind(query, f.body, f.work);
    require(invalid.status == SteeringStatus::invalidInput && invalid.branch == 0
                && !invalid.composition && source.calls == 1,
            "a foreign payload is refused even with identical keys, without fallback");
    source.callback = [](std::size_t, const SteeringRecipe&, WorkBudget&) {
        return SteeringRecipeBinding{SteeringStatus::ready, {}, 0};
    };
    require(program.bind(query, f.body, f.work).status == SteeringStatus::invalidInput,
            "ready requires an owned binding");
    source.callback = [](std::size_t, const SteeringRecipe& recipe, WorkBudget& work) {
        auto result = recipe.bind(SteeringComposition{}, work);
        result.status = SteeringStatus::missingTargetMotion;
        return result;
    };
    require(program.bind(query, f.body, f.work).status == SteeringStatus::invalidInput,
            "refusal cannot publish a binding");
    source.callback = [](std::size_t, const SteeringRecipe&, WorkBudget&) {
        return SteeringRecipeBinding{static_cast<SteeringStatus>(-1), {}, 0};
    };
    require(program.bind(query, f.body, f.work).status == SteeringStatus::invalidInput,
            "unknown callback status is rejected");
    source.callback = [](std::size_t, const SteeringRecipe&, WorkBudget&) {
        return SteeringRecipeBinding{SteeringStatus::missingFacingObservation, {}, 0};
    };
    auto missing = program.bind(query, f.body, f.work);
    require(missing.status == SteeringStatus::missingFacingObservation && missing.branch == 0
                && !missing.composition && source.calls == 5,
            "selected data failure propagates with its branch, never another acquisition");
    const SteeringChoice fixed = foreign;
    require(bindSteeringChoice(fixed, SteeringRequest{query}, f.body, f.work).status
                    == SteeringStatus::invalidInput
                && source.calls == 5,
            "a query cannot replace a configured fixed recipe");
}
void queryOwnership() {
    Fixture f;
    auto built = SteeringProgramBuilder(f.guards(), limits, f.work, f.memory)
                     .when(f.recipe(steeringAlgorithms::pursue))
                     .otherwise(f.recipe())
                     .build();
    auto retained = std::move(built.program);
    ObservationSource source;
    source.callback = [&](std::size_t branch, const SteeringRecipe& recipe, WorkBudget& work) {
        require(branch == 0, "expected current branch");
        SteeringTargetMotion motion{{1, 2, 3}, {1, 1}, {2, 1}, 2, 3};
        const auto copy = recipe;
        retained.reset();
        // Both input and pointee die at callback return. The kernel must retain
        // its program payload through identity checks and return only a snapshot.
        return copy.bind(SteeringComposition{.target = {{9, 0, 0}, &motion}}, work);
    };
    auto result = retained->bind(SteeringProgramQuery{2, source}, f.body, f.work);
    require(result.composition && result.branch == 0 && !retained,
            "acquisition survives retirement of all calling program owners");
    auto copied = *result.composition;
    result.composition.reset();
    require(copied.view().target.motion->velocity == Vec3{1, 2, 3}
                && copied.view().target.motion->sampledAt == 2,
            "returned observation and shared recipe survive callback temporaries and moves");
    f.settings.prediction = SteeringPredictionSettings{1, 4};
    auto stale = f.registry.compose(
        copied.view(), f.body, .25, f.settings, f.work, f.memory, SteeringEpoch{{1, 1}, 4});
    require(stale.status == SteeringStatus::staleTarget,
            "acquisition never refreshes or physically certifies the stored observation");
}
void queryResources() {
    Fixture f;
    const auto program = f.program();
    ObservationSource source;
    source.callback = [](std::size_t, const SteeringRecipe& recipe, WorkBudget& work) {
        auto bound = recipe.bind(SteeringComposition{}, work);
        bound.work = std::numeric_limits<std::uint64_t>::max();
        return bound;
    };
    const SteeringProgramQuery query{3, source};
    WorkBudget measured{1000};
    auto made = program.bind(query, f.body, measured);
    const std::array<SteeringComposition, 3> inputs{};
    auto direct = program.bind(inputs, f.body, f.work);
    require(made.composition && made.work == measured.used() && made.work == direct.work + 1,
            "source work report is ignored; only actual grant consumption is reported");
    WorkBudget exact{made.work}, shortBind{made.work - 1}, shortDispatch{made.work - 2};
    f.memory.refuse = true;
    require(program.bind(query, f.body, exact).composition.has_value(),
            "exact query grant fits without allocation from inherited upstreams");
    auto refused = program.bind(query, f.body, shortBind);
    require(refused.status == SteeringStatus::workLimit && refused.branch == 0
                && !refused.composition && refused.work == shortBind.used(),
            "one less credit refuses the chosen binding with no grant renewal");
    const auto calls = source.calls;
    refused = program.bind(query, f.body, shortDispatch);
    require(refused.status == SteeringStatus::workLimit && refused.branch == 0
                && source.calls == calls,
            "dispatch is reserved before invoking the source");
    source.callback = [](std::size_t, const SteeringRecipe& recipe, WorkBudget& work) {
        auto result = recipe.bind(SteeringComposition{}, work);
        const auto ignored = work.consume(work.limit());
        (void)ignored;
        return result;
    };
    refused = program.bind(query, f.body, f.work);
    require(refused.status == SteeringStatus::workLimit && !refused.composition
                && refused.branch == 0 && f.work.exhausted(),
            "ignored source exhaustion still invalidates an otherwise ready binding");
    for (const bool allocation : {false, true}) {
        WorkBudget work{1000};
        source.callback = [allocation](std::size_t,
                                       const SteeringRecipe&,
                                       WorkBudget& grant) -> SteeringRecipeBinding {
            require(grant.consume(1), "exception fixture credit");
            if (allocation)
                throw std::bad_alloc();
            throw std::runtime_error("source failure");
        };
        auto failed = program.bind(query, f.body, work);
        require(failed.status
                        == (allocation ? SteeringStatus::allocationFailure
                                       : SteeringStatus::callbackFailure)
                    && failed.branch == 0 && !failed.composition && failed.work == work.used(),
                "source exception is contained and reports its real debit and chosen branch");
    }
    std::printf("query binding work=%llu allocations=0; source payload/work costs are additional\n",
                static_cast<unsigned long long>(made.work));
}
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
    require(!copy.guards() && !copy.choice(0)
                && !copy.bind(std::span<const SteeringComposition>{}, body, work).composition,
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
        if (category == "query-order")
            queryOrder();
        else if (category == "distance")
            distanceSelection();
        else if (category == "distance-refusals")
            distanceRefusals();
        else if (category == "distance-resources")
            distanceResources();
        else if (category == "query-validity")
            queryValidity();
        else if (category == "query-ownership")
            queryOwnership();
        else if (category == "query-resources")
            queryResources();
        else if (category == "composition")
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
