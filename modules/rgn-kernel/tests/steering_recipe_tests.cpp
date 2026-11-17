// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/motion/steering_recipe.h>
#include <rgn/motion/steering_guard.h>
#include "support/tracking_resource.h"
#include <array>
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>

namespace {
using namespace rgn;
using rgn_tests::TrackingResource;
constexpr SteeringRecipeLimits limits{1024, 65536};
constexpr SteeringEpoch epoch{{1, 1}, 2};
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
template <class T>
concept TemporaryView = requires(T&& value) { std::move(value).view(); };
static_assert(!TemporaryView<BoundSteeringComposition>);
static_assert(requires(const BoundSteeringComposition& value) { value.view(); });
struct Fixture {
    TrackingResource memory;
    WorkBudget work{100000};
    SteeringRegistry registry;
    MovementState body{{}, {}, {}, 0};
    SteeringTargetMotion motion{{.5, 0, .25}, {1, 1}, {2, 1}, 2, 3};
    SteeringFacingObservation facing{{0, 0, 1}, {}, epoch};
    SteeringSettings settings{10,
                              100,
                              0,
                              1,
                              4,
                              4096,
                              {},
                              SteeringPredictionSettings{1, 4},
                              SteeringRangeSettings{6, 7, 8, 2},
                              SteeringTangentialSettings{2.5},
                              SteeringFacingSettings{2, 4, 100},
                              SteeringPlaneSettings{2}};
    SteeringComposition input{
        .target = {{9, 0, 0}, &motion},
        .tangentNormal = Vec3{0, 1, 0},
        .facing = SteeringFacingRequest{.observed = &facing, .planeNormal = Vec3{0, 1, 0}}};
    SteeringRecipe full() {
        auto built = SteeringRecipeBuilder(limits, work, memory)
                         .radial(steeringAlgorithms::maintainRange)
                         .tangential(steeringAlgorithms::strafe)
                         .facing(steeringAlgorithms::faceTarget)
                         .build(registry);
        require(built.recipe.has_value(), "full recipe");
        return std::move(*built.recipe);
    }
    SteeringEvaluation evaluate(const BoundSteeringComposition& bound, SteeringEpoch time = epoch) {
        return registry.compose(bound.view(), body, .25, settings, work, memory, time);
    }
};
void axes() {
    Fixture f;
    auto recipe = f.full();
    const auto keys = recipe.axes();
    require(keys.radial == steeringAlgorithms::maintainRange
                && keys.tangential == steeringAlgorithms::strafe
                && keys.facing == steeringAlgorithms::faceTarget && !keys.linear,
            "typed axes");
    const auto allocations = f.memory.allocations;
    auto bound = recipe.bind(f.input, f.work);
    require(bound.status == SteeringStatus::ready && bound.composition, "bind fresh values");
    require(f.memory.allocations == allocations && bound.work == 1,
            "keyless binding does not allocate");
    auto expected = f.input;
    expected.radial = steeringAlgorithms::maintainRange;
    expected.tangential = steeringAlgorithms::strafe;
    expected.facing->strategy = steeringAlgorithms::faceTarget;
    auto reference = f.registry.compose(expected, f.body, .25, f.settings, f.work, f.memory, epoch);
    auto actual = f.evaluate(*bound.composition);
    require(actual.status == SteeringStatus::ready && actual.velocity == reference.velocity
                && actual.angularVelocity == reference.angularVelocity,
            "same native multi-axis calculation");
    auto normal = SteeringRecipeBuilder(limits, f.work, f.memory)
                      .normal(steeringAlgorithms::maintainPlane)
                      .build(f.registry);
    SteeringComposition normalInput{
        .normal = SteeringPlaneRequest{.target = {{0, 0, 0}, {0, 1, 0}, 1, epoch}}};
    auto normalBound = normal.recipe->bind(normalInput, f.work);
    require(normalBound.composition
                && normalBound.composition->view().normal->strategy
                       == steeringAlgorithms::maintainPlane,
            "normal strategy owns its key");
    auto drive = SteeringRecipeBuilder(limits, f.work, f.memory)
                     .drive(steeringAlgorithms::moveVelocity)
                     .build(f.registry);
    SteeringComposition driveInput{
        .drive = SteeringDriveRequest{.target = SteeringVelocityTarget{{1, 0, 0}}, .epoch = epoch}};
    auto driven = drive.recipe->bind(driveInput, f.work);
    require(driven.composition && f.evaluate(*driven.composition).status == SteeringStatus::ready,
            "direct drive uses the same interpreter");
    auto rate = SteeringRecipeBuilder(limits, f.work, f.memory).normalVelocity().build(f.registry);
    SteeringComposition rateInput{.normalVelocity =
                                      SteeringNormalVelocityTarget{{0, 1, 0}, 0, epoch}};
    auto regulated = rate.recipe->bind(rateInput, f.work);
    require(regulated.composition
                && f.evaluate(*regulated.composition).status == SteeringStatus::ready,
            "literal zero normal velocity");
}
void ownership() {
    TrackingResource memory;
    SteeringRegistry registry;
    require(registry.add(std::string(120, 'q'),
                         [](const SteeringInput&, const SteeringSettings&, WorkContext&) {
                             return SteeringVelocity{SteeringStatus::ready, Vec3{}};
                         }),
            "register custom key ownership fixture");
    std::optional<BoundSteeringComposition> kept;
    {
        WorkBudget work{100000};
        SteeringRecipeBuilder builder(limits, work, memory);
        std::string key(120, 'q');
        builder.linear(key).facing(std::string(steeringAlgorithms::faceTarget));
        key.assign(120, 'z');
        auto recipe = builder.build(registry);
        require(recipe.recipe && *recipe.recipe->axes().linear == std::string(120, 'q'),
                "temporary/source key owned before terminal");
        SteeringTargetMotion motion{{1, 2, 3}, {1, 1}, {2, 1}, 2, 3};
        SteeringFacingObservation facing{{0, 0, 1}, {}, epoch};
        SteeringFacingObservation attitude{{1, 0, 0}, {}, epoch};
        SteeringDisplacementPrediction prediction{{2, 0, 0}, .5, epoch};
        SteeringAngularVelocityTarget angular{{0, 1, 0}, epoch};
        SteeringFrameObservation frame{{1, 2, 3}, {0, 0, 1}, {0, 1, 0}, {}, {}, epoch, {3, 1}};
        SteeringComposition input{
            .target = {{9, 0, 0}, &motion},
            .facing = SteeringFacingRequest{.observed = &facing,
                                            .target = SteeringTarget{{4, 5, 6}, &motion},
                                            .prediction = &prediction,
                                            .attitudeTarget = &attitude,
                                            .angularVelocityTarget = &angular},
            .orbitFrame = &frame};
        auto binding = recipe.recipe->bind(input, work);
        require(binding.composition.has_value(),
                "ownership snapshot is not a physical certificate");
        kept = std::move(binding.composition);
        motion.velocity = {};
        facing.forward = {};
        attitude.forward = {};
        prediction.displacement = {};
        angular.velocity = {};
        frame.origin = {};
    }
    require(kept && memory.live > 0, "binding keeps keys after recipe/builder/source destruction");
    auto copy = *kept;
    const auto original = kept->view();
    const auto copied = copy.view();
    require(original.target.motion != copied.target.motion
                && copied.target.motion->velocity == Vec3{1, 2, 3}
                && copied.facing->observed->forward == Vec3{0, 0, 1}
                && copied.facing->target->motion->velocity == Vec3{1, 2, 3}
                && copied.facing->attitudeTarget->forward == Vec3{1, 0, 0}
                && copied.facing->prediction->displacement == Vec3{2, 0, 0}
                && copied.facing->angularVelocityTarget->velocity == Vec3{0, 1, 0}
                && copied.orbitFrame->origin == Vec3{1, 2, 3},
            "seven records owned and readdressed");
    auto moved = std::move(copy);
    kept.reset();
    require(moved.view().target.motion->velocity == Vec3{1, 2, 3} && !copy.view().linear,
            "move fixes pointers via new views; moved-from binding is empty");
    std::printf("inline steering binding bytes=%zu\n", sizeof(BoundSteeringComposition));
}
void validity() {
    Fixture f;
    require(!SteeringRecipeBuilder(limits, f.work, f.memory).build(f.registry).recipe,
            "no fake empty recipe");
    require(SteeringRecipeBuilder(limits, f.work, f.memory).linear("").build(f.registry).status
                == SteeringStatus::invalidInput,
            "empty selection key");
    require(SteeringRecipeBuilder(limits, f.work, f.memory)
                    .linear(steeringAlgorithms::seek)
                    .radial(steeringAlgorithms::maintainRange)
                    .build(f.registry)
                    .status
                == SteeringStatus::invalidInput,
            "incompatible bases");
    require(SteeringRecipeBuilder(limits, f.work, f.memory)
                    .normal(steeringAlgorithms::maintainPlane)
                    .normalVelocity()
                    .build(f.registry)
                    .status
                == SteeringStatus::incompatibleAxis,
            "incompatible normal modes");
    require(SteeringRecipeBuilder(limits, f.work, f.memory)
                    .linear("test.absent")
                    .build(f.registry)
                    .status
                == SteeringStatus::unknownStrategy,
            "unknown algorithms are not available recipes");
    require(SteeringRecipeBuilder(limits, f.work, f.memory)
                    .facing(steeringAlgorithms::seek)
                    .build(f.registry)
                    .status
                == SteeringStatus::incompatibleAxis,
            "registered strategy must support its axis");
    for (const auto correction : {SteeringAxis::tangential, SteeringAxis::normal}) {
        SteeringRecipeBuilder passive(limits, f.work, f.memory);
        passive.drive(steeringAlgorithms::coast);
        if (correction == SteeringAxis::tangential)
            passive.tangential(steeringAlgorithms::strafe);
        else
            passive.normal(steeringAlgorithms::maintainPlane);
        const auto result = passive.build(f.registry);
        require(result.status == SteeringStatus::incompatibleAxis && !result.recipe,
                "intrinsically passive drive cannot publish a recipe with translation correction");
    }
    const auto passiveRate = SteeringRecipeBuilder(limits, f.work, f.memory)
                                 .drive(steeringAlgorithms::coast)
                                 .normalVelocity()
                                 .build(f.registry);
    require(passiveRate.status == SteeringStatus::incompatibleAxis && !passiveRate.recipe,
            "a normal velocity is also an active translation correction");
    const auto passiveTurn = SteeringRecipeBuilder(limits, f.work, f.memory)
                                 .drive(steeringAlgorithms::coast)
                                 .facing(steeringAlgorithms::faceTarget)
                                 .build(f.registry);
    require(bool(passiveTurn.recipe), "a passive drive can publish independent orientation");
    auto recipe = f.full();
    auto replacement = f.input;
    replacement.radial = steeringAlgorithms::maintainBand;
    require(recipe.bind(replacement, f.work).status == SteeringStatus::invalidInput,
            "no key override");
    replacement = f.input;
    replacement.linear = steeringAlgorithms::seek;
    require(recipe.bind(replacement, f.work).status == SteeringStatus::invalidInput,
            "no added axis");
    replacement = f.input;
    replacement.facing.reset();
    require(recipe.bind(replacement, f.work).status == SteeringStatus::missingFacingObservation,
            "selected dynamic block required");
    auto tracking = SteeringRecipeBuilder(limits, f.work, f.memory)
                        .linear(steeringAlgorithms::pursue)
                        .build(f.registry);
    SteeringComposition target{.target = {{9, 0, 0}, &f.motion}};
    auto old = tracking.recipe->bind(target, f.work);
    require(old.composition && f.evaluate(*old.composition).status == SteeringStatus::ready,
            "fresh target");
    const SteeringEpoch later{epoch.frame, 4};
    require(f.evaluate(*old.composition, later).status == SteeringStatus::staleTarget,
            "binding never retimestamps");
    f.motion.sampledAt = 4;
    f.motion.validUntil = 5;
    auto fresh = tracking.recipe->bind(target, f.work);
    require(fresh.composition
                && f.evaluate(*fresh.composition, later).status == SteeringStatus::ready
                && f.evaluate(*old.composition, later).status == SteeringStatus::staleTarget,
            "one recipe, independent dated bindings");
    auto facing = recipe.bind(f.input, f.work);
    require(f.evaluate(*facing.composition, later).status != SteeringStatus::ready,
            "old facing is still refused");
}
SteeringRecipeBuild longRecipe(WorkBudget& work,
                               TrackingResource& memory,
                               const SteeringRegistry& registry,
                               SteeringRecipeLimits cap = limits) {
    return SteeringRecipeBuilder(cap, work, memory).linear(std::string(120, 'k')).build(registry);
}
void resources() {
    TrackingResource memory;
    SteeringRegistry registry;
    require(registry.add(std::string(120, 'k'),
                         [](const SteeringInput&, const SteeringSettings&, WorkContext&) {
                             return SteeringVelocity{SteeringStatus::ready, Vec3{}};
                         }),
            "register resource-fixture strategy");
    std::uint64_t credits;
    std::size_t peak;
    {
        WorkBudget work{100000};
        auto result = longRecipe(work, memory, registry);
        require(result.recipe.has_value(), "long key resource witness");
        credits = result.statistics.work;
        peak = result.statistics.peakBytes;
        require(result.statistics.keyBytes == 120, "characters reported");
        std::printf("recipe key bytes=120 credits=%llu peak=%zu\n",
                    static_cast<unsigned long long>(credits),
                    peak);
    }
    require(memory.live == 0, "setup storage released");
    for (unsigned shortage = 0; shortage <= 1; ++shortage) {
        {
            WorkBudget work{credits - shortage};
            auto result = longRecipe(work, memory, registry);
            require(shortage ? result.status == SteeringStatus::workLimit && !result.recipe
                             : result.status == SteeringStatus::ready && bool(result.recipe),
                    "exact setup work");
        }
        {
            WorkBudget work{100000};
            auto cap = limits;
            cap.maximumBytes = peak - shortage;
            auto result = longRecipe(work, memory, registry, cap);
            require(shortage ? result.status == SteeringStatus::memoryLimit && !result.recipe
                             : result.status == SteeringStatus::ready && bool(result.recipe),
                    "exact setup memory");
        }
        require(memory.live == 0, "no partial recipe leak");
    }
    WorkBudget work{100000};
    auto cap = limits;
    cap.maximumKeyBytes = 119;
    require(longRecipe(work, memory, registry, cap).status == SteeringStatus::termLimit,
            "character cap");
    auto built = SteeringRecipeBuilder(limits, work, memory)
                     .linear(steeringAlgorithms::seek)
                     .build(registry);
    SteeringComposition input{.target = {{3, 0, 0}}, .linear = steeringAlgorithms::seek};
    const auto allocations = memory.allocations;
    for (unsigned shortage = 0; shortage <= 1; ++shortage) {
        WorkBudget bindWork{1 + steeringAlgorithms::seek.size() - shortage};
        auto result = built.recipe->bind(input, bindWork);
        require(shortage ? result.status == SteeringStatus::workLimit && !result.composition
                         : result.status == SteeringStatus::ready && bool(result.composition),
                "exact bind work");
    }
    memory.refuse = true;
    WorkBudget bindWork{10000};
    require(built.recipe->bind(input, bindWork).composition.has_value()
                && memory.allocations == allocations,
            "binding allocates no upstream bytes");
    memory.refuse = false;
}
void composition() {
    Fixture f;
    auto guards = SteeringGuardBuilder({1, 1, 1, 4096}, f.work, f.memory)
                      .test({SteeringSupportCondition::present, {}})
                      .build();
    auto left = SteeringRecipeBuilder(limits, f.work, f.memory)
                    .linear(steeringAlgorithms::seek)
                    .build(f.registry);
    auto right = SteeringRecipeBuilder(limits, f.work, f.memory)
                     .drive(steeringAlgorithms::brake)
                     .build(f.registry);
    require(guards.guards && left.recipe && right.recipe, "compose native ingredients");
    for (bool supported : {false, true}) {
        f.body.support = supported ? std::optional{MovementSupport{1}} : std::nullopt;
        auto branch = selectSteeringBranch(guards.guards->view(), 1, 1, f.body, f.work);
        SteeringComposition input;
        if (supported)
            input.target.position = {4, 1, 2};
        else
            input.drive = SteeringDriveRequest{.target = SteeringBrakeTarget{2}, .epoch = epoch};
        auto binding = (branch.branch == 0 ? left.recipe : right.recipe)->bind(input, f.work);
        require(binding.composition
                    && f.evaluate(*binding.composition).status == SteeringStatus::ready,
                "guard then binding then unchanged registry");
    }
}
}
int main(int argc, char** argv) {
    try {
        if (argc != 2)
            return 2;
        const std::string_view name = argv[1];
        if (name == "axes")
            axes();
        else if (name == "ownership")
            ownership();
        else if (name == "validity")
            validity();
        else if (name == "resources")
            resources();
        else if (name == "composition")
            composition();
        else
            return 2;
        std::printf("steering recipe %s passed\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "steering recipe: %s\n", error.what());
        return 1;
    }
}
