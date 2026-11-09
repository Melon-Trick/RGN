// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/navigation.h>
#include "support/tracking_resource.h"
#include <cstdio>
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
};
NavigationConfiguration resolve(const NavigationSettings& common,
                                const NavigationOverrides* profile = nullptr,
                                const NavigationOverrides* request = nullptr,
                                NavigationOverridePolicy policy = {.steeringRecipe = true}) {
    auto builder = NavigationConfigurationBuilder().common(common, {1, 1}).requestPolicy(policy);
    if (profile)
        builder.profile(*profile, {2, 1});
    if (request)
        builder.request(*request, {3, 1});
    auto result = builder.resolve({4, 1}, 128);
    require(bool(result.configuration), "recipe configuration resolves");
    return std::move(*result.configuration);
}
void resolution() {
    Fixture f;
    auto common = settings();
    common.steeringRecipe = f.recipe(steeringAlgorithms::seek);
    NavigationOverrides profile, request;
    profile.steeringRecipe = f.recipe(steeringAlgorithms::arrive);
    request.steeringRecipe = f.recipe(steeringAlgorithms::seek);
    const auto root = resolve(common);
    const auto selected = resolve(common, &profile);
    const auto query = resolve(common, &profile, &request);
    require(root.origins().steeringRecipe == ConfigurationOrigin::common
                && selected.origins().steeringRecipe == ConfigurationOrigin::profile
                && query.origins().steeringRecipe == ConfigurationOrigin::request,
            "whole recipe section follows common/profile/request origins");
    require(selected.values().steeringRecipe->axes().linear == steeringAlgorithms::arrive
                && query.values().steeringRecipe->axes().linear == steeringAlgorithms::seek
                && query.provenance().request == SourceRevision{3, 1},
            "selected mode and revision are frozen by the same resolver");
    NavigationOverrides inherit;
    const auto inherited = resolve(common, &profile, &inherit);
    require(inherited.origins().steeringRecipe == ConfigurationOrigin::profile
                && inherited.values().steeringRecipe->axes().linear == steeringAlgorithms::arrive,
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
    common.steeringRecipe = moved;
    profile.steeringRecipe = valid;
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
    common.steeringRecipe = f.recipe(steeringAlgorithms::seek);
    NavigationOverrides request;
    request.steeringRecipe = common.steeringRecipe;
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
                          .requestPolicy({.steeringRecipe = true})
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
                && replacement.configuration->origins().steeringRecipe
                       == ConfigurationOrigin::request,
            "an explicit grant permits an atomic request snapshot");
    require(NavigationConfigurationBuilder()
                    .base(*replacement.configuration)
                    .resolve({7, 1}, 128)
                    .status
                == ConfigurationStatus::invalidSettings,
            "request snapshots never become another request's base");
    require(allowed.origins().steeringRecipe == ConfigurationOrigin::common,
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
        common.steeringRecipe = f.recipe(temporary);
        temporary.assign(128, 'x');
        key = common.steeringRecipe->axes().linear->data();
        allocations = f.memory.allocations;
        owner = resolve(common);
        require(owner->values().steeringRecipe->axes().linear->data() == key
                    && f.memory.allocations == allocations,
                "configuration shares immutable keys without another allocation");
    }
    auto copy = *owner;
    auto derived = NavigationConfigurationBuilder().base(copy).resolve({9, 1}, 128);
    require(derived.configuration
                && derived.configuration->values().steeringRecipe->axes().linear->data() == key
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
    common.steeringRecipe = f.recipe(steeringAlgorithms::arrive);
    NavigationOverrides profile;
    profile.steeringRecipe = f.recipe(steeringAlgorithms::seek);
    auto limit = NavigationConfigurationBuilder()
                     .common(common, {1, 1})
                     .profile(profile, {2, 1})
                     .requestPolicy({})
                     .resolve({3, 1}, searchAlgorithms::aStar.size());
    require(limit.status == ConfigurationStatus::keyLimit && !limit.configuration,
            "recipe keys in every layer obey the existing key limit");
    common.steeringRecipe = profile.steeringRecipe;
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
        if (category == "resolution")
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
