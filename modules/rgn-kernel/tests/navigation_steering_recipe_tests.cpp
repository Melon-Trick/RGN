// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/navigation.h>
#include <rgn/navigation/profile.h>
#include "support/tracking_resource.h"
#include <cstdio>
#include <array>
#include <stdexcept>
#include <string_view>

namespace {
using namespace rgn;
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
NavigationSettings settings() {
    NavigationSettings value{std::string(searchAlgorithms::aStar),
                             {8, 16, 4096},
                             {4096, 1e-6, 1e-6},
                             {8, 4096, 4096},
                             {1e-6, 1e-6, 1e-6, .25, 4096},
                             4096};
    value.steering = SteeringSettings{10, 100, 0, 1, 4, 4096};
    return value;
}
struct Fixture {
    rgn_tests::TrackingResource memory;
    SteeringRegistry registry;
    WorkBudget setup{10000};
    SteeringRecipe recipe(std::string_view key) {
        auto result = SteeringRecipeBuilder({128, 4096}, setup, memory).linear(key).build(registry);
        require(bool(result.recipe), "recipe built");
        return std::move(*result.recipe);
    }
    SteeringProgram program() {
        auto guards = SteeringGuardBuilder({1, 1, 1, 4096}, setup, memory)
                          .test({SteeringSupportCondition::any, 0})
                          .build();
        auto result = SteeringProgramBuilder(*guards.guards, {2, 4096}, setup, memory)
                          .when(recipe(steeringAlgorithms::arrive))
                          .otherwise(recipe(steeringAlgorithms::seek))
                          .build();
        require(bool(result.program), "conditional program built");
        return *result.program;
    }
};
NavigationConfiguration resolve(const NavigationSettings& common,
                                const NavigationOverrides* profile = nullptr,
                                const NavigationOverrides* request = nullptr,
                                NavigationOverridePolicy policy = {.steeringChoice = true}) {
    auto builder = NavigationConfigurationBuilder().common(common, {1, 1}).requestPolicy(policy);
    if (profile)
        builder.profile(*profile, {2, 1});
    if (request)
        builder.request(*request, {3, 1});
    auto result = builder.resolve({4, 1}, 128);
    require(bool(result.configuration), "recipe configuration resolves");
    return std::move(*result.configuration);
}
void programResolution() {
    Fixture f;
    auto common = settings();
    common.steeringChoice = f.recipe(steeringAlgorithms::seek);
    NavigationOverrides profile, request;
    profile.steeringChoice = f.program();
    request.steeringChoice = f.recipe(steeringAlgorithms::arrive);
    auto selected = resolve(common, &profile);
    auto queried = resolve(common, &profile, &request);
    require(std::holds_alternative<SteeringProgram>(*selected.values().steeringChoice)
                && selected.origins().steeringChoice == ConfigurationOrigin::profile
                && std::holds_alternative<SteeringRecipe>(*queried.values().steeringChoice)
                && queried.origins().steeringChoice == ConfigurationOrigin::request,
            "one choice section replaces recipe/program across common/profile/request");
    const std::array<SteeringComposition, 2> inputs{SteeringComposition{.target = {{9, 0, 0}}},
                                                    SteeringComposition{.target = {{0, 0, 9}}}};
    NavigationBuilder builder;
    builder.configuration(selected);
    WorkBudget work{1000};
    auto result = builder.composeSteering(
        f.registry, SteeringProgramInput{inputs}, MovementState{}, .25, work, f.memory);
    require(result.status == SteeringStatus::ready && result.branch == 0 && result.velocity->x > 0,
            "profile chooses first branch using fresh observation");
    MovementState moving{{}, {1, 0, 0}, {}, 0};
    result = builder.composeSteering(
        f.registry, SteeringProgramInput{inputs}, moving, .25, work, f.memory);
    require(result.status == SteeringStatus::ready && result.branch == 1 && result.velocity->z > 0,
            "same captured program chooses fallback on a later state");
    require(builder.composeSteering(f.registry, inputs[0], moving, .25, work, f.memory).status
                    == SteeringStatus::invalidInput
                && builder.steer(f.registry, {}, moving, .25, work, f.memory).status
                       == SteeringStatus::invalidInput,
            "single composition and weighted terms cannot bypass a configured program");
    auto moved = f.program();
    const auto retained = std::move(moved);
    common.steeringChoice = moved;
    require(NavigationConfigurationBuilder()
                    .common(common, {1, 1})
                    .profile(profile, {2, 1})
                    .requestPolicy({})
                    .resolve({4, 1}, 128)
                    .status
                == ConfigurationStatus::invalidSettings,
            "moved-from program refuses even under a later valid replacement");
}
void programPermissions() {
    Fixture f;
    auto common = settings();
    common.steeringChoice = f.program();
    NavigationOverrides request;
    request.steeringChoice = f.recipe(steeringAlgorithms::seek);
    require(NavigationConfigurationBuilder()
                    .common(common, {1, 1})
                    .request(request, {2, 1})
                    .requestPolicy({.steering = true})
                    .resolve({3, 1}, 128)
                    .status
                == ConfigurationStatus::forbiddenOverride,
            "steering settings permission cannot replace the program");
    auto selected = resolve(common, nullptr, &request);
    require(std::holds_alternative<SteeringRecipe>(*selected.values().steeringChoice),
            "choice permission allows typed replacement, without adding physical capabilities");
    const auto root = resolve(common, nullptr, nullptr, {});
    require(NavigationConfigurationBuilder()
                    .base(root)
                    .requestPolicy({.steeringChoice = true})
                    .resolve({5, 1}, 128)
                    .status
                == ConfigurationStatus::forbiddenOverride,
            "a derived root cannot grant itself program replacement");
}
void programLifetime() {
    Fixture f;
    std::optional<NavigationProfile> retained;
    {
        auto common = settings();
        auto source = f.program();
        WorkBudget setup{10000};
        auto captured = NavigationConfigurationBuilder()
                            .common(common, {1, 1})
                            .requestPolicy({.steeringChoice = true})
                            .capture({128, 0, 0, 0, 0, 65536}, setup, f.memory);
        require(bool(captured.input), "capture common native steering");
        NavigationProfileBuilder builder(
            *captured.input, {2, 1}, {3, 1}, {0, 0, 65536}, setup, f.memory);
        auto built = builder.steering(*common.steering)
                         .program(source)
                         .recipe(f.recipe(steeringAlgorithms::seek))
                         .program(source)
                         .end()
                         .build({128, {0, 0, 0, 0}, 0, 0}, setup, f.memory);
        require(built.profile
                    && built.profile->configuration.origins().steeringChoice
                           == ConfigurationOrigin::profile,
                "fluent program/recipe setters replace one owned choice before publication");
        retained = std::move(built.profile);
        NavigationOverrides layer;
        layer.steeringChoice = f.recipe(steeringAlgorithms::seek);
        auto collided = NavigationConfigurationBuilder()
                            .common(common, {1, 1})
                            .profile(layer, {2, 1})
                            .requestPolicy({})
                            .capture({128, 0, 0, 0, 0, 65536}, setup, f.memory);
        NavigationProfileBuilder collision(
            *collided.input, {2, 1}, {3, 1}, {0, 0, 65536}, setup, f.memory);
        require(!collision.steering(*common.steering)
                     .program(source)
                     .end()
                     .build({128, {0, 0, 0, 0}, 0, 0}, setup, f.memory)
                     .profile,
                "captured recipe and fluent program collide in the same profile block");
    }
    NavigationBuilder builder;
    builder.configuration(retained->configuration);
    retained.reset();
    const std::array<SteeringComposition, 2> inputs{SteeringComposition{.target = {{9, 0, 0}}},
                                                    SteeringComposition{}};
    WorkBudget runtime{1000};
    auto result = builder.composeSteering(
        f.registry, SteeringProgramInput{inputs}, MovementState{}, .25, runtime, f.memory);
    require(result.status == SteeringStatus::ready && result.branch == 0,
            "published profile retains program after every setup owner and grant dies");
}
void programResources() {
    Fixture f;
    auto common = settings();
    auto program = f.program();
    const auto maximum = program.statistics().maximumKeyBytes;
    require(maximum == steeringAlgorithms::arrive.size(), "program caches largest inherited key");
    common.steeringChoice = program;
    require(NavigationConfigurationBuilder()
                    .common(common, {1, 1})
                    .requestPolicy({})
                    .resolve({2, 1}, maximum - 1)
                    .status
                == ConfigurationStatus::keyLimit,
            "preflight key limit covers every branch without a traversal grant");
    auto configured = resolve(common);
    NavigationBuilder builder;
    builder.configuration(configured);
    const std::array<SteeringComposition, 2> inputs{SteeringComposition{.target = {{9, 0, 0}}},
                                                    SteeringComposition{}};
    const SteeringRequest request = SteeringProgramInput{inputs};
    WorkBudget measured{1000};
    auto success =
        builder.composeSteering(f.registry, request, MovementState{}, .25, measured, f.memory);
    require(success.status == SteeringStatus::ready && success.statistics.work == measured.used(),
            "selection, binding and real evaluation share one reported cumulative grant");
    WorkBudget exact{measured.used()}, shortWork{measured.used() - 1};
    require(
        builder.composeSteering(f.registry, request, MovementState{}, .25, exact, f.memory).status
            == SteeringStatus::ready,
        "exact runtime grant fits");
    auto refused =
        builder.composeSteering(f.registry, request, MovementState{}, .25, shortWork, f.memory);
    require(refused.status == SteeringStatus::workLimit && refused.branch == 0 && !refused.velocity,
            "selected work refusal retains index and publishes no preference");
}
void resolution() {
    Fixture f;
    auto common = settings();
    common.steeringChoice = f.recipe(steeringAlgorithms::seek);
    NavigationOverrides profile, request;
    profile.steeringChoice = f.recipe(steeringAlgorithms::arrive);
    request.steeringChoice = f.recipe(steeringAlgorithms::seek);
    const auto root = resolve(common);
    const auto selected = resolve(common, &profile);
    const auto query = resolve(common, &profile, &request);
    require(root.origins().steeringChoice == ConfigurationOrigin::common
                && selected.origins().steeringChoice == ConfigurationOrigin::profile
                && query.origins().steeringChoice == ConfigurationOrigin::request,
            "whole recipe section follows common/profile/request origins");
    require(std::get<SteeringRecipe>(*selected.values().steeringChoice).axes().linear
                    == steeringAlgorithms::arrive
                && std::get<SteeringRecipe>(*query.values().steeringChoice).axes().linear
                       == steeringAlgorithms::seek
                && query.provenance().request == SourceRevision{3, 1},
            "selected mode and revision are frozen by the same resolver");
    NavigationOverrides inherit;
    const auto inherited = resolve(common, &profile, &inherit);
    require(inherited.origins().steeringChoice == ConfigurationOrigin::profile
                && std::get<SteeringRecipe>(*inherited.values().steeringChoice).axes().linear
                       == steeringAlgorithms::arrive,
            "absence inherits without disabling the recipe");
    common.steering.reset();
    auto missing = NavigationConfigurationBuilder()
                       .common(common, {1, 1})
                       .requestPolicy({})
                       .resolve({2, 1}, 128);
    require(missing.status == ConfigurationStatus::invalidSettings && !missing.configuration,
            "recipe requires effective steering settings");
    common = settings();
    auto moved = f.recipe(steeringAlgorithms::seek);
    const auto valid = std::move(moved);
    require(bool(valid.axes().linear), "moved-to recipe stays valid");
    common.steeringChoice = moved;
    profile.steeringChoice = valid;
    auto invalid = NavigationConfigurationBuilder()
                       .common(common, {1, 1})
                       .profile(profile, {2, 1})
                       .requestPolicy({})
                       .resolve({3, 1}, 128);
    require(invalid.status == ConfigurationStatus::invalidSettings && !invalid.configuration,
            "empty moved-from recipe is refused even when replaced by a later layer");
}
void permissions() {
    Fixture f;
    auto common = settings();
    common.steeringChoice = f.recipe(steeringAlgorithms::seek);
    NavigationOverrides request;
    request.steeringChoice = common.steeringChoice;
    auto denied = NavigationConfigurationBuilder()
                      .common(common, {1, 1})
                      .request(request, {2, 1})
                      .requestPolicy({.steering = true})
                      .resolve({3, 1}, 128);
    require(denied.status == ConfigurationStatus::forbiddenOverride && !denied.configuration,
            "steering parameters never grant recipe replacement, even for an equal value");
    const auto root = resolve(common, nullptr, nullptr, {});
    auto escalation = NavigationConfigurationBuilder()
                          .base(root)
                          .requestPolicy({.steeringChoice = true})
                          .resolve({5, 1}, 128);
    require(escalation.status == ConfigurationStatus::forbiddenOverride
                && !escalation.configuration,
            "derived snapshot cannot widen the root recipe permission");
    const auto allowed = resolve(common);
    auto replacement = NavigationConfigurationBuilder()
                           .base(allowed)
                           .request(request, {5, 1})
                           .resolve({6, 1}, 128);
    require(replacement.configuration
                && replacement.configuration->origins().steeringChoice
                       == ConfigurationOrigin::request,
            "an explicit grant permits an atomic request snapshot");
    require(NavigationConfigurationBuilder()
                    .base(*replacement.configuration)
                    .resolve({7, 1}, 128)
                    .status
                == ConfigurationStatus::invalidSettings,
            "request snapshots never become another request's base");
    require(allowed.origins().steeringChoice == ConfigurationOrigin::common,
            "request publication leaves the source unchanged");
}
void lifetime() {
    Fixture f;
    std::optional<NavigationConfiguration> owner;
    const char* key{};
    std::size_t allocations{};
    {
        auto common = settings();
        std::string temporary(steeringAlgorithms::seek);
        common.steeringChoice = f.recipe(temporary);
        temporary.assign(128, 'x');
        key = std::get<SteeringRecipe>(*common.steeringChoice).axes().linear->data();
        allocations = f.memory.allocations;
        owner = resolve(common);
        require(std::get<SteeringRecipe>(*owner->values().steeringChoice).axes().linear->data()
                        == key
                    && f.memory.allocations == allocations,
                "configuration shares immutable keys without another allocation");
    }
    auto copy = *owner;
    auto derived = NavigationConfigurationBuilder().base(copy).resolve({9, 1}, 128);
    require(derived.configuration
                && std::get<SteeringRecipe>(*derived.configuration->values().steeringChoice)
                           .axes()
                           .linear->data()
                       == key
                && f.memory.allocations == allocations,
            "copy/base snapshots retain the same bounded storage");
    owner.reset();
    copy = resolve(settings());
    require(f.memory.live > 0, "last derived snapshot still owns the recipe");
    WorkBudget work{1000};
    NavigationBuilder builder;
    builder.configuration(*derived.configuration);
    const SteeringComposition inputs{.target = {{8, 0, 0}}};
    const auto before = work.used();
    const auto result =
        builder.composeSteering(f.registry, inputs, MovementState{}, .25, work, f.memory);
    require(result.status == SteeringStatus::ready && result.velocity && result.velocity->x > 0
                && result.statistics.work == work.used() - before,
            "keyless current inputs use the surviving choice and count exactly one bind");
    derived.configuration.reset();
    require(f.memory.live > 0, "builder keeps the resolved recipe after input destruction");
    builder = NavigationBuilder{};
    require(f.memory.live == 0, "the final captured configuration releases the recipe allocation");
}
void resources() {
    Fixture f;
    auto common = settings();
    common.steeringChoice = f.recipe(steeringAlgorithms::arrive);
    NavigationOverrides profile;
    profile.steeringChoice = f.recipe(steeringAlgorithms::seek);
    auto limit = NavigationConfigurationBuilder()
                     .common(common, {1, 1})
                     .profile(profile, {2, 1})
                     .requestPolicy({})
                     .resolve({3, 1}, searchAlgorithms::aStar.size());
    require(limit.status == ConfigurationStatus::keyLimit && !limit.configuration,
            "recipe keys in every layer obey the existing key limit");
    common.steeringChoice = profile.steeringChoice;
    const auto config = resolve(common);
    NavigationBuilder builder;
    builder.configuration(config);
    const auto allocations = f.memory.allocations;
    WorkBudget empty{0};
    const SteeringComposition inputs{.target = {{8, 0, 0}}};
    const auto refused =
        builder.composeSteering(f.registry, inputs, MovementState{}, .25, empty, f.memory);
    require(refused.status == SteeringStatus::workLimit && !refused.velocity
                && f.memory.allocations == allocations,
            "zero grant refuses binding without allocation or hidden renewal");
    WorkBudget work{1000};
    auto conflicting = inputs;
    conflicting.linear = steeringAlgorithms::arrive;
    const auto conflict =
        builder.composeSteering(f.registry, conflicting, MovementState{}, .25, work, f.memory);
    require(conflict.status == SteeringStatus::invalidInput && !conflict.velocity,
            "current input cannot replace the fixed mode");
    const auto weighted = builder.steer(f.registry, {}, MovementState{}, .25, work, f.memory);
    require(weighted.status == SteeringStatus::invalidInput && !weighted.velocity,
            "weighted terms cannot bypass the fixed recipe");
    const auto actual =
        builder.composeSteering(f.registry, inputs, MovementState{}, .25, work, f.memory);
    auto raw = inputs;
    raw.linear = steeringAlgorithms::seek;
    const auto reference =
        f.registry.compose(raw, MovementState{}, .25, *common.steering, work, f.memory);
    require(actual.status == SteeringStatus::ready && actual.velocity == reference.velocity,
            "ordinary shared calculation still runs after refusal");
}
}
int main(int argc, char** argv) {
    try {
        require(argc == 2, "one recipe configuration category");
        const std::string_view category(argv[1]);
        if (category == "program-resolution")
            programResolution();
        else if (category == "program-permissions")
            programPermissions();
        else if (category == "program-lifetime")
            programLifetime();
        else if (category == "program-resources")
            programResources();
        else if (category == "resolution")
            resolution();
        else if (category == "permissions")
            permissions();
        else if (category == "lifetime")
            lifetime();
        else if (category == "resources")
            resources();
        else
            require(false, "unknown recipe configuration category");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
