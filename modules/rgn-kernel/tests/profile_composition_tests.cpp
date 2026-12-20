// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/profile.h>
#include <rgn/navigation/navigation.h>
#include "support/ground_scene.h"
#include "support/volume_scene.h"
#include <array>
#include <chrono>
#include <cstdio>
#include <functional>
#include <limits>
#include <stdexcept>
#include <utility>
#include <type_traits>
#include <tuple>

namespace {
using namespace rgn;
constexpr std::uint64_t credits = 100000000;
constexpr NavigationCaptureLimits captureLimits{8192, 16, 32, 32, 64, 1 << 20};
constexpr NavigationCompositionLimits composeLimits{4096, 8, 65536};
constexpr NavigationResolutionLimits limits{512, {16, 8192, 64, 1 << 20}, 32, 1 << 20};
constexpr NavigationOverridePolicy allowed{
    true, true, true, true, true, true, true, true, true, true};
constexpr SearchLimits searchLimits{10000, 20000, 4 << 20};
template <class Builder>
constexpr bool temporaryRouting = requires(Builder&& value) { std::move(value).routing(); };
template <class Builder>
constexpr bool temporarySmoothing = requires(Builder&& value, const SmoothingSettings& settings) {
    std::move(value).smoothing(settings);
};
template <class Builder>
constexpr bool temporarySteering = requires(Builder&& value, const SteeringSettings& settings) {
    std::move(value).steering(settings);
};
template <class Builder>
constexpr bool temporaryFollowing =
    requires(Builder&& value, const PathFollowingSettings& settings) {
        std::move(value).following(settings, std::size_t{});
    };
static_assert(!temporaryFollowing<NavigationProfileBuilder>);
static_assert(!temporaryRouting<NavigationProfileBuilder>
              && !temporarySmoothing<NavigationProfileBuilder>
              && !temporarySteering<NavigationProfileBuilder>);
static_assert(
    !std::is_reference_v<decltype(std::declval<NavigationProfileBuilder::Routing>().search(
        std::string_view{}, std::declval<SearchLimits>()))>);
static_assert(!std::is_reference_v<decltype(std::declval<NavigationProfileBuilder::Smoothing>()
                                                .then(std::string_view{}))>);

void require(bool value, const char* text) {
    if (!value)
        throw std::runtime_error(text);
}
NavigationSettings settings() {
    return {std::string(searchAlgorithms::aStar),
            searchLimits,
            {1 << 20, 1e-7, 1e-7},
            {256, 4 << 20, 1 << 20},
            {1e-6, 1e-6, 1e-6, .125, 1 << 16},
            1 << 20};
}
SmoothingSettings smoothingSettings(std::size_t passes = 8) {
    SmoothingSettings value{"", 128, 32, 8, 32, 1 << 20, 1 << 20};
    value.maximumPasses = passes;
    value.gradient = SmoothingGradientSettings{1, .1, 1, .001, 4};
    value.natural = SmoothingNaturalSettings{1, .01};
    return value;
}
SteeringSettings localSettings() {
    return {10, 100, 0, 1, 4, 65536};
}
SteeringRecipe recipe(WorkBudget& work,
                      std::pmr::memory_resource& memory,
                      std::string_view key = steeringAlgorithms::seek) {
    SteeringRegistry registry;
    auto result = SteeringRecipeBuilder({128, 4096}, work, memory).linear(key).build(registry);
    require(bool(result.recipe), "fluent steering recipe fixture");
    return std::move(*result.recipe);
}
NavigationConfigurationInput input(WorkBudget& work,
                                   std::pmr::memory_resource& memory,
                                   NavigationOverridePolicy policy = allowed,
                                   bool following = false) {
    auto common = settings();
    std::array<double, 3> weights{1, .5, 0};
    if (following) {
        common.steering = SteeringSettings{10, 100, 0, 1, 4, 65536};
        common.following = NavigationFollowingSettings{
            {std::string(steeringAlgorithms::seek), 1, 1000, 8, 8, 32, 8, 512, 65536},
            weights,
            65536};
    }
    auto captured = NavigationConfigurationBuilder()
                        .common(common, {1, 1})
                        .requestPolicy(policy)
                        .capture(captureLimits, work, memory);
    require(bool(captured.input), "captured common input");
    return std::move(*captured.input);
}
void configure(NavigationProfileBuilder& builder,
               std::string_view search = searchAlgorithms::aStar,
               std::string_view repair = searchAlgorithms::dStarLite) {
    builder.routing()
        .search(search, searchLimits)
        .repair(repair, {1 << 20, 32}, {5, 1})
        .end()
        .smoothing(smoothingSettings())
        .then(smoothingAlgorithms::greedyShortcut)
        .then(smoothingAlgorithms::catmullRom)
        .end();
}
NavigationConfigurationInput capturedProfile(const NavigationOverrides& sections,
                                             WorkBudget& work,
                                             std::pmr::memory_resource& memory) {
    auto captured = NavigationConfigurationBuilder()
                        .common(settings(), {1, 1})
                        .profile(sections, {2, 1})
                        .requestPolicy(allowed)
                        .capture(captureLimits, work, memory);
    require(bool(captured.input), "captured typed profile input");
    return std::move(*captured.input);
}
NavigationOverrides typedSections(WorkBudget& work,
                                  std::pmr::memory_resource& memory,
                                  std::span<const double> weights) {
    NavigationOverrides sections;
    sections.strategy = std::string(searchAlgorithms::dijkstra);
    sections.search = SearchLimits{0, 0, 0};
    sections.checks = MovementChecks{8192, .01, .02};
    sections.sequence = MovementSequenceLimits{64, 32768, 16384};
    sections.execution = MovementExecutionSettings{.01, .02, .03, .25, 8192};
    sections.maximumPathBytes = 0;
    sections.incremental = NavigationIncrementalResources{32768, 8};
    sections.steering = SteeringSettings{10, 100, 0, 1, 4, 65536};
    sections.smoothing = smoothingSettings();
    sections.smoothing->chain = {std::string(smoothingAlgorithms::naturalCubic)};
    sections.following = NavigationFollowingSettings{
        {std::string(steeringAlgorithms::seek), 1, 1000, 8, 8, 32, 8, 512, 65536}, weights, 65536};
    sections.steeringAvoidance = AvoidancePhaseSettings{{7, 1}, .01, 16, 8};
    SteeringRegistry registry;
    auto recipe = SteeringRecipeBuilder({128, 4096}, work, memory)
                      .linear(steeringAlgorithms::seek)
                      .build(registry);
    require(bool(recipe.recipe), "captured profile recipe fixture");
    sections.steeringChoice = std::move(recipe.recipe);
    return sections;
}
void composition() {
    rgn_tests::TrackingResource memory;
    WorkBudget work{credits};
    auto source = input(work, memory);
    {
        auto parameters = localSettings();
        NavigationProfileBuilder builder(source, {2, 1}, {3, 1}, composeLimits, work, memory);
        auto steering = builder.steering(parameters);
        steering.recipe(recipe(work, memory))
            .recipe(recipe(work, memory, steeringAlgorithms::arrive))
            .avoidance({{7, 1}, .01, 16, 8})
            .avoidance({{7, 1}, .02, 0, 4});
        parameters.maximumSpeed = 999;
        require(&steering.end() == &builder, "steering returns the same named profile owner");
        auto selected = builder.build(limits, work, memory);
        require(selected.profile && !selected.profile->repair, "native steering profile built");
        const auto& config = selected.profile->configuration;
        require(config.values().steering->maximumSpeed == 10
                    && std::get<SteeringRecipe>(*config.values().steeringChoice).axes().linear
                           == steeringAlgorithms::arrive
                    && config.values().steeringAvoidance->maximumNeighbors == 0
                    && config.values().steeringAvoidance->trackingError == .02
                    && config.origins().steering == ConfigurationOrigin::profile
                    && config.origins().steeringChoice == ConfigurationOrigin::profile
                    && config.origins().steeringAvoidance == ConfigurationOrigin::profile
                    && builder.compositionStatistics().keyBytes == 0,
                "fixed settings copied, shared recipe replaced, zero quota and origins preserved");
        steering.avoidance({{7, 1}, .02, 16, 4});
        require(builder.build(limits, work, memory).status == ConfigurationStatus::invalidSettings,
                "an expired steering proxy cannot reopen the sealed composition");
    }
    for (auto search : {searchAlgorithms::aStar, searchAlgorithms::dijkstra}) {
        for (auto repair :
             {searchAlgorithms::lpaStar, searchAlgorithms::dStarLite, searchAlgorithms::dStar}) {
            NavigationProfileBuilder builder(source, {2, 1}, {3, 1}, composeLimits, work, memory);
            configure(builder, search, repair);
            const auto result = builder.build(limits, work, memory);
            require(
                result.profile && result.profile->repair
                    && result.profile->configuration.values().strategy == search
                    && result.profile->repair->values().strategy == repair
                    && result.profile->configuration.origins().strategy
                           == ConfigurationOrigin::profile
                    && result.profile->configuration.provenance().profile == SourceRevision{2, 1}
                    && result.profile->repair->provenance().request == SourceRevision{5, 1},
                "routing joins two searches and three native incremental selections in one owner");
            const auto& passes = result.profile->configuration.values().smoothing->chain;
            require(passes.size() == 2 && passes[0] == smoothingAlgorithms::greedyShortcut
                        && passes[1] == smoothingAlgorithms::catmullRom,
                    "explicit pass order reaches the canonical profile");
            require(builder.build(limits, work, memory).status
                        == ConfigurationStatus::invalidSettings,
                    "composition build is sealed, never an implicit retry");
        }
    }
    NavigationProfileBuilder inherited(source, {2, 1}, {3, 1}, composeLimits, work, memory);
    const auto unchanged = inherited.build(limits, work, memory);
    require(unchanged.profile && !unchanged.profile->repair
                && !unchanged.profile->configuration.values().smoothing
                && unchanged.profile->configuration.values().strategy == searchAlgorithms::aStar,
            "absent subchains inherit common settings without adding a repair");
    NavigationProfileBuilder zero(source, {2, 1}, {3, 1}, composeLimits, work, memory);
    zero.routing().search(searchAlgorithms::dijkstra, {0, 0, 0});
    const auto literal = zero.build(limits, work, memory);
    require(literal.profile && literal.profile->configuration.values().search.maximumStates == 0
                && literal.profile->configuration.values().search.maximumBytes == 0,
            "explicit zero search quotas remain literal values");
    const std::array<double, 3> weights{1, .5, 0};
    auto sections = typedSections(work, memory, weights);
    auto captured = capturedProfile(sections, work, memory);
    NavigationProfileBuilder complete(captured, {2, 1}, {3, 1}, composeLimits, work, memory);
    const auto all = complete.build(limits, work, memory);
    require(bool(all.profile), "all typed sections reach the composed owner");
    const auto& values = all.profile->configuration.values();
    const auto& origins = all.profile->configuration.origins();
    require(values.strategy == searchAlgorithms::dijkstra && values.search.maximumStates == 0
                && values.checks.positionTolerance == .01 && values.sequence.maximumPhases == 64
                && values.execution.maximumStep == .25 && values.maximumPathBytes == 0
                && values.incremental->maximumChangedStates == 8
                && values.steering->maximumSpeed == 10
                && values.smoothing->chain[0] == smoothingAlgorithms::naturalCubic
                && values.following->weights[1] == .5
                && values.steeringAvoidance->frame == SourceRevision{7, 1}
                && std::get<SteeringRecipe>(*values.steeringChoice).axes().linear
                       == steeringAlgorithms::seek,
            "all twelve sections, explicit zeros and shared recipe survive without flattening");
    for (const auto origin : {origins.strategy,
                              origins.search,
                              origins.checks,
                              origins.sequence,
                              origins.execution,
                              origins.path,
                              *origins.incremental,
                              *origins.steering,
                              *origins.smoothing,
                              *origins.following,
                              *origins.steeringAvoidance,
                              *origins.steeringChoice})
        require(origin == ConfigurationOrigin::profile, "each section keeps its profile origin");
    require(all.profile->configuration.provenance().common == SourceRevision{1, 1}
                && all.profile->configuration.provenance().profile == SourceRevision{2, 1}
                && all.profile->configuration.provenance().effective == SourceRevision{3, 1},
            "completion preserves distinct common, profile and effective revisions");
    sections.strategy.reset();
    sections.search.reset();
    sections.smoothing.reset();
    NavigationProfileBuilder extended(
        capturedProfile(sections, work, memory), {2, 1}, {3, 1}, composeLimits, work, memory);
    configure(extended);
    const auto joined = extended.build(limits, work, memory);
    require(joined.profile && joined.profile->repair
                && joined.profile->configuration.values().execution.maximumStep == .25
                && joined.profile->configuration.values().smoothing->chain.size() == 2
                && joined.profile->repair->values().strategy == searchAlgorithms::dStarLite,
            "disjoint subchains complete a captured profile and canonical repair snapshot");
}
void lifetime() {
    rgn_tests::TrackingResource sourceMemory, setupMemory, resultMemory;
    WorkBudget setup{credits}, runtime{credits};
    std::optional<NavigationProfile> result;
    {
        NavigationProfileBuilder builder(
            input(setup, sourceMemory), {2, 1}, {3, 1}, composeLimits, setup, setupMemory);
        builder.routing()
            .search(std::string(120, 's'), searchLimits)
            .repair(std::string(100, 'r'), {0, 0}, {5, 1})
            .end()
            .smoothing(smoothingSettings())
            .then(std::string(90, 'p'))
            .then("x")
            .then("x")
            .end();
        auto proxy = builder.routing();
        proxy.search(std::string(120, 't'), searchLimits);
        auto built = builder.build(limits, runtime, resultMemory);
        require(bool(built.profile), "temporary keys become owned before the expression ends");
        result = std::move(built.profile);
    }
    require(sourceMemory.live == 0 && setupMemory.live == 0 && result
                && result->configuration.values().strategy == std::string(120, 't')
                && result->repair->values().strategy == std::string(100, 'r')
                && result->configuration.values().smoothing->chain[0] == std::string(90, 'p')
                && result->configuration.values().smoothing->chain[1] == "x"
                && result->configuration.values().smoothing->chain[2] == "x",
            "profile survives input, builder and proxies; duplicates and replacement are explicit");
    auto copy = *result;
    result.reset();
    require(copy.configuration.values().smoothing->chain.size() == 3,
            "published profile copies share stable data");
    {
        WorkBudget capturedWork{credits};
        std::array<double, 3> weights{1, .5, 0};
        auto sections = typedSections(capturedWork, sourceMemory, weights);
        NavigationProfileBuilder builder(capturedProfile(sections, capturedWork, sourceMemory),
                                         {2, 1},
                                         {3, 1},
                                         composeLimits,
                                         setup,
                                         setupMemory);
        sections = {};
        weights = {0, 0, 0};
        result = std::move(builder.build(limits, runtime, resultMemory).profile);
    }
    require(result && setupMemory.live == 0
                && result->configuration.values().following->weights[1] == .5
                && std::get<SteeringRecipe>(*result->configuration.values().steeringChoice)
                           .axes()
                           .linear
                       == steeringAlgorithms::seek,
            "captured weights and recipe survive local sources and builder destruction");
    result.reset();
    require(sourceMemory.live == 0, "last recipe/input owner releases source storage");
    {
        rgn_tests::TrackingResource recipeMemory;
        {
            NavigationProfileBuilder builder(
                input(setup, sourceMemory), {2, 1}, {3, 1}, composeLimits, setup, setupMemory);
            builder.steering(localSettings()).recipe(recipe(setup, recipeMemory));
            result = std::move(builder.build(limits, runtime, resultMemory).profile);
        }
        require(result && sourceMemory.live == 0 && setupMemory.live == 0 && recipeMemory.live > 0
                    && std::get<SteeringRecipe>(*result->configuration.values().steeringChoice)
                               .axes()
                               .linear
                           == steeringAlgorithms::seek,
                "temporary prebuilt recipe outlives source, builder and setup storage");
        result.reset();
        require(recipeMemory.live == 0,
                "last profile releases the independent shared recipe payload");
    }
}
void permissions() {
    rgn_tests::TrackingResource memory;
    WorkBudget work{credits};
    {
        auto common = settings();
        common.routingDomains = NavigationRoutingDomains::ground;
        auto captured = NavigationConfigurationBuilder()
                            .common(common, {1, 1})
                            .requestPolicy(allowed)
                            .capture(captureLimits, work, memory);
        require(bool(captured.input), "captured common routing policy");
        NavigationProfileBuilder refused(
            *captured.input, {2, 1}, {3, 1}, composeLimits, work, memory);
        refused.routing().domains(NavigationRoutingDomains::groundAndVolume);
        require(refused.build(limits, work, memory).status
                    == ConfigurationStatus::forbiddenOverride,
                "a profile cannot widen the common provider policy");
        NavigationProfileBuilder inherited(
            *captured.input, {2, 1}, {3, 1}, composeLimits, work, memory);
        auto built = inherited.build(limits, work, memory);
        require(built.profile
                    && built.profile->configuration.values().routingDomains
                           == NavigationRoutingDomains::ground
                    && built.profile->configuration.origins().routingDomains
                           == ConfigurationOrigin::common,
                "common routing policy is captured and inherited");
        NavigationOverrides changes;
        changes.routingDomains = NavigationRoutingDomains::groundAndVolume;
        require(built.profile->request({changes, {4, 1}}, limits, work, memory).status
                    == ConfigurationStatus::forbiddenOverride,
                "request resolution cannot change provider permission");
        NavigationProfileBuilder invalid(
            *captured.input, {2, 1}, {3, 1}, composeLimits, work, memory);
        invalid.routing().domains(static_cast<NavigationRoutingDomains>(0));
        require(invalid.build(limits, work, memory).status == ConfigurationStatus::invalidSettings,
                "an empty provider set is refused");
    }
    for (unsigned collision = 0; collision < 3; ++collision) {
        auto common = settings();
        common.steering = localSettings();
        NavigationOverrides sections;
        auto selected = recipe(work, memory);
        if (collision == 0)
            sections.steering = localSettings();
        else if (collision == 1)
            sections.steeringChoice = selected;
        else
            sections.steeringAvoidance = AvoidancePhaseSettings{{7, 1}, .01, 16, 8};
        auto captured = NavigationConfigurationBuilder()
                            .common(common, {1, 1})
                            .profile(sections, {2, 1})
                            .requestPolicy({})
                            .capture(captureLimits, work, memory);
        require(bool(captured.input), "captured steering section fixture");
        NavigationProfileBuilder builder(
            *captured.input, {2, 1}, {3, 1}, composeLimits, work, memory);
        auto steering = builder.steering(localSettings());
        if (collision == 1)
            steering.recipe(selected);
        if (collision == 2)
            steering.avoidance({{7, 1}, .01, 16, 8});
        const auto result = builder.build(limits, work, memory);
        require(!result.profile && result.status == ConfigurationStatus::invalidSettings,
                "each steering section collision refuses even for equal values");
    }
    {
        NavigationProfileBuilder builder(
            input(work, memory, {}), {2, 1}, {3, 1}, composeLimits, work, memory);
        auto selected = recipe(work, memory);
        builder.steering(localSettings()).recipe(selected);
        auto root = builder.build(limits, work, memory);
        require(bool(root.profile), "profile settings do not need a request grant");
        NavigationOverrides changes;
        changes.steeringChoice = selected;
        NavigationProfileRequest query{changes, {4, 1}};
        require(root.profile->request(query, limits, work, memory).status
                    == ConfigurationStatus::forbiddenOverride,
                "the steering subchain never grants later recipe replacement");
    }
    for (unsigned invalid = 0; invalid < 3; ++invalid) {
        NavigationProfileBuilder builder(
            input(work, memory), {2, 1}, {3, 1}, composeLimits, work, memory);
        auto parameters = localSettings();
        if (invalid == 0)
            parameters.maximumAcceleration = -1;
        auto steering = builder.steering(parameters);
        if (invalid == 1)
            builder.steering(parameters);
        if (invalid == 2)
            steering.avoidance({{7, 1}, -1, 16, 8});
        const auto result = builder.build(limits, work, memory);
        require(
            !result.profile && result.status == ConfigurationStatus::invalidSettings,
            "native physical validators and duplicate declaration refusal remain authoritative");
    }
    auto source = input(work, memory, {});
    NavigationProfileBuilder denied(source, {2, 1}, {3, 1}, composeLimits, work, memory);
    configure(denied);
    require(denied.build(limits, work, memory).status == ConfigurationStatus::forbiddenOverride,
            "routing does not grant strategy/incremental request permissions for repair");
    NavigationProfileBuilder noRepair(source, {2, 1}, {3, 1}, composeLimits, work, memory);
    noRepair.routing().search(searchAlgorithms::dijkstra, searchLimits);
    require(bool(noRepair.build(limits, work, memory).profile),
            "initial trusted profile search is distinct from future request permission");
    NavigationProfileBuilder adaptive(source, {2, 1}, {3, 1}, composeLimits, work, memory);
    adaptive.smoothing(smoothingSettings())
        .mode()
        .mode(SmoothingMode::comfortable)
        .mode(SmoothingMode::balanced)
        .end();
    const auto automatic = adaptive.build(limits, work, memory);
    require(bool(automatic.profile), "typed adaptive builder modes");
    const auto passes = automatic.profile->configuration.values().smoothing->strategies();
    require(passes.size() == 3 && passes[0] == smoothingAlgorithms::adaptiveOptimal
                && passes[1] == smoothingAlgorithms::adaptiveComfort
                && passes[2] == smoothingAlgorithms::adaptiveBalanced,
            "the default adaptive mode is optimal and the explicit modes preserve order");
    for (unsigned caseId = 0; caseId < 4; ++caseId) {
        NavigationProfileBuilder builder(source, {2, 1}, {3, 1}, composeLimits, work, memory);
        if (caseId == 0)
            builder.smoothing(smoothingSettings()); // Explicit empty selection.
        if (caseId == 1)
            builder.smoothing(smoothingSettings())
                .then(smoothingAlgorithms::greedyShortcut)
                .end()
                .smoothing(smoothingSettings());
        if (caseId == 2) {
            auto parameters = smoothingSettings();
            parameters.strategy = std::string(smoothingAlgorithms::greedyShortcut);
            builder.smoothing(parameters);
        }
        if (caseId == 3)
            builder.repair({std::string(searchAlgorithms::dStarLite), {0, 0}, {5, 1}});
        require(builder.build(limits, work, memory).status == ConfigurationStatus::invalidSettings,
                "no empty/duplicate smoothing declaration or mixed legacy setup");
    }
    auto common = settings();
    NavigationOverrides existing;
    existing.maximumPathBytes = 0;
    auto attached = NavigationConfigurationBuilder()
                        .common(common, {1, 1})
                        .profile(existing, {2, 1})
                        .requestPolicy(allowed)
                        .capture(captureLimits, work, memory);
    NavigationProfileBuilder duplicate(
        *attached.input, {3, 1}, {4, 1}, composeLimits, work, memory);
    require(duplicate.build(limits, work, memory).status == ConfigurationStatus::invalidSettings,
            "a captured profile role cannot be silently replaced by another profile");
    for (unsigned collision = 0; collision < 3; ++collision) {
        NavigationOverrides sections;
        if (collision == 0)
            sections.strategy = std::string(searchAlgorithms::aStar);
        else if (collision == 1)
            sections.search = searchLimits;
        else {
            sections.smoothing = smoothingSettings();
            sections.smoothing->chain = {std::string(smoothingAlgorithms::greedyShortcut)};
        }
        NavigationProfileBuilder builder(
            capturedProfile(sections, work, memory), {2, 1}, {3, 1}, composeLimits, work, memory);
        configure(builder);
        const auto rejected = builder.build(limits, work, memory);
        require(rejected.status == ConfigurationStatus::invalidSettings && !rejected.profile,
                "same-revision section collisions refuse, including equal search settings");
    }
    existing.execution = settings().execution;
    existing.execution->maximumStep = 0;
    NavigationProfileBuilder invalid(
        capturedProfile(existing, work, memory), {2, 1}, {3, 1}, composeLimits, work, memory);
    invalid.routing().search(searchAlgorithms::dijkstra, searchLimits);
    require(invalid.build(limits, work, memory).status == ConfigurationStatus::invalidSettings,
            "disjoint routing cannot conceal invalid captured physics");
    existing = {};
    for (unsigned role = 0; role < 3; ++role) {
        auto raw = NavigationConfigurationBuilder().common(common, {1, 1}).requestPolicy(allowed);
        MovementRequestOverrides movements{};
        auto resolved = raw.resolve({3, 1}, limits, work, memory);
        if (role == 0)
            raw = NavigationConfigurationBuilder().base(*resolved.configuration);
        else if (role == 1)
            raw.request(existing, {4, 1});
        else
            raw.movementRequest(movements, {4, 1});
        auto frozen = raw.capture(captureLimits, work, memory);
        require(bool(frozen.input), "non-profile role is capturable data");
        NavigationProfileBuilder builder(
            *frozen.input, {2, 1}, {3, 1}, composeLimits, work, memory);
        require(builder.build(limits, work, memory).status == ConfigurationStatus::invalidSettings,
                "base, request and movement-request roles remain excluded from profile assembly");
    }
    auto restricted = NavigationConfigurationBuilder()
                          .common(common, {1, 1})
                          .profile(existing, {2, 1})
                          .requestPolicy({})
                          .capture(captureLimits, work, memory);
    NavigationProfileBuilder noEscalation(
        *restricted.input, {2, 1}, {3, 1}, composeLimits, work, memory);
    configure(noEscalation);
    require(noEscalation.build(limits, work, memory).status
                == ConfigurationStatus::forbiddenOverride,
            "captured profile completion does not grant repair permissions");
}
struct HookMemory final : std::pmr::memory_resource {
    rgn_tests::TrackingResource tracked;
    std::function<void()> hook;
    bool armed{}, retireArmed{};
    void* do_allocate(std::size_t bytes, std::size_t alignment) override {
        if (armed && hook) {
            armed = false;
            hook();
        }
        return tracked.allocate(bytes, alignment);
    }
    void do_deallocate(void* pointer, std::size_t bytes, std::size_t alignment) override {
        if (retireArmed && hook) {
            retireArmed = false;
            hook();
        }
        tracked.deallocate(pointer, bytes, alignment);
    }
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return &other == this;
    }
};
void capturedResources() {
    rgn_tests::TrackingResource sourceMemory;
    WorkBudget sourceWork{credits};
    const std::array<double, 3> weights{1, .5, 0};
    auto sections = typedSections(sourceWork, sourceMemory, weights);
    sections.strategy.reset();
    sections.search.reset();
    sections.smoothing.reset();
    auto source = capturedProfile(sections, sourceWork, sourceMemory);
    std::uint64_t requiredWork{};
    std::size_t allocations{}, followingBytes{};
    for (unsigned attempt = 0; attempt < 4; ++attempt) {
        rgn_tests::TrackingResource setupMemory, resultMemory;
        WorkBudget setup{credits}, runtime{attempt == 0 ? credits : requiredWork - (attempt == 2)};
        NavigationProfileBuilder builder(source, {2, 1}, {3, 1}, composeLimits, setup, setupMemory);
        configure(builder);
        auto bounded = limits;
        if (attempt == 3)
            bounded.maximumFollowingBytes = followingBytes - 1;
        const auto result = builder.build(bounded, runtime, resultMemory);
        if (attempt == 0) {
            require(bool(result.profile), "measured captured-profile resolution");
            requiredWork = runtime.used();
            allocations = resultMemory.allocations;
            followingBytes = result.memory.followingPeakBytes;
            require(followingBytes > 0, "new following payload remains counted");
            std::printf(
                "captured fluent runtimeWork=%llu followingPeak=%zu resultAllocations=%zu\n",
                static_cast<unsigned long long>(requiredWork),
                followingBytes,
                allocations);
        } else if (attempt == 1)
            require(bool(result.profile), "exact captured-profile resolution work succeeds");
        else
            require(!result.profile && !resultMemory.live
                        && result.status
                               == (attempt == 2 ? ConfigurationStatus::workLimit
                                                : ConfigurationStatus::memoryLimit),
                    "one less work/table byte refuses captured completion atomically");
    }
    for (std::size_t failure = 0; failure < allocations; ++failure) {
        rgn_tests::TrackingResource setupMemory, resultMemory;
        resultMemory.successfulLimit = failure;
        WorkBudget setup{credits}, runtime{credits};
        NavigationProfileBuilder builder(source, {2, 1}, {3, 1}, composeLimits, setup, setupMemory);
        configure(builder);
        const auto result = builder.build(limits, runtime, resultMemory);
        require(!result.profile && result.status == ConfigurationStatus::allocationFailure
                    && !resultMemory.live,
                "each captured-profile publication fault releases unpublished tables");
    }
}
void steeringResources() {
    rgn_tests::TrackingResource sourceMemory;
    WorkBudget sourceWork{credits};
    auto source = input(sourceWork, sourceMemory);
    auto selected = recipe(sourceWork, sourceMemory);
    NavigationCompositionStatistics measured{};
    std::uint64_t terminalWork{};
    for (unsigned bound = 0; bound < 5; ++bound) {
        rgn_tests::TrackingResource setupMemory, resultMemory;
        NavigationCompositionLimits bounds{
            0, 0, bound == 0 ? composeLimits.maximumBytes : measured.peakBytes};
        if (bound == 3)
            --bounds.maximumBytes;
        WorkBudget setup{bound == 0 ? credits : measured.work - (bound == 2)};
        WorkBudget runtime{bound == 0 ? credits : terminalWork - (bound == 4)};
        NavigationProfileBuilder builder(source, {2, 1}, {3, 1}, bounds, setup, setupMemory);
        builder.steering(localSettings()).recipe(selected).avoidance({{7, 1}, .01, 0, 8});
        const auto result = builder.build(limits, runtime, resultMemory);
        if (bound < 2) {
            require(bool(result.profile),
                    "fixed steering setup succeeds at exact structural bounds");
            if (bound == 0) {
                measured = builder.compositionStatistics();
                terminalWork = runtime.used();
                require(measured.keyBytes == 0 && measured.passes == 0,
                        "a shared recipe adds no new key/pass collection");
                std::printf("steering fluent setupWork=%llu setupPeak=%zu terminalWork=%llu\n",
                            static_cast<unsigned long long>(measured.work),
                            measured.peakBytes,
                            static_cast<unsigned long long>(terminalWork));
            }
        } else {
            require(!result.profile && resultMemory.live == 0
                        && result.status
                               == (bound == 3 ? ConfigurationStatus::memoryLimit
                                              : ConfigurationStatus::workLimit),
                    "one less setup work, setup byte or terminal work refuses atomically");
            WorkBudget renewed{credits};
            require(builder.build(limits, renewed, resultMemory).status
                        == ConfigurationStatus::invalidSettings,
                    "fresh work cannot reopen the first attempted terminal");
        }
    }
    {
        HookMemory recipeMemory;
        rgn_tests::TrackingResource setupMemory, resultMemory;
        WorkBudget setup{credits}, runtime{credits};
        auto previous = std::optional{recipe(sourceWork, recipeMemory)};
        NavigationProfileBuilder builder(source, {2, 1}, {3, 1}, composeLimits, setup, setupMemory);
        auto steering = builder.steering(localSettings()).recipe(*previous);
        previous.reset();
        recipeMemory.hook = [&] { builder.routing().search("host.reentrant", searchLimits); };
        recipeMemory.retireArmed = true;
        steering.recipe(selected);
        const auto result = builder.build(limits, runtime, resultMemory);
        require(!result.profile && result.status == ConfigurationStatus::invalidSettings
                    && recipeMemory.tracked.live == 0,
                "last-payload retirement cannot reenter a recipe replacement or leak its storage");
    }
}
void resources() {
    steeringResources();
    capturedResources();
    rgn_tests::TrackingResource sourceMemory;
    WorkBudget sourceWork{credits};
    auto source = input(sourceWork, sourceMemory, allowed, true);
    NavigationCompositionStatistics measured{};
    std::size_t setupAllocations{}, resultAllocations{}, followingBytes{};
    std::uint64_t runtimeWork{};
    {
        rgn_tests::TrackingResource setupMemory, resultMemory;
        WorkBudget setup{credits}, runtime{credits};
        auto* previous = std::pmr::set_default_resource(std::pmr::null_memory_resource());
        NavigationProfileBuilder builder(source, {2, 1}, {3, 1}, composeLimits, setup, setupMemory);
        configure(builder);
        std::pmr::set_default_resource(previous);
        measured = builder.compositionStatistics();
        setupAllocations = setupMemory.allocations;
        auto result = builder.build(limits, runtime, resultMemory);
        require(result.profile && result.memory.followingResidentBytes > 0
                    && result.profile->repair->followingStatistics().sharedTable,
                "initial/new following payload is counted once and shared by repair");
        followingBytes = result.memory.followingPeakBytes;
        resultAllocations = resultMemory.allocations;
        runtimeWork = runtime.used();
    }
    std::printf(
        "fluent setup work=%llu keys=%zu passes=%zu resident=%zu peak=%zu allocations=%zu resultAllocations=%zu runtimeWork=%llu\n",
        static_cast<unsigned long long>(measured.work),
        measured.keyBytes,
        measured.passes,
        measured.residentBytes,
        measured.peakBytes,
        setupAllocations,
        resultAllocations,
        static_cast<unsigned long long>(runtimeWork));
    for (std::size_t fail = 0; fail < setupAllocations; ++fail) {
        rgn_tests::TrackingResource setupMemory, resultMemory;
        setupMemory.successfulLimit = fail;
        WorkBudget setup{credits}, runtime{credits};
        {
            NavigationProfileBuilder builder(
                source, {2, 1}, {3, 1}, composeLimits, setup, setupMemory);
            configure(builder);
            const auto result = builder.build(limits, runtime, resultMemory);
            require(result.status == ConfigurationStatus::allocationFailure && !result.profile
                        && !resultMemory.live,
                    "setup allocation failure latches and cannot publish a profile");
        }
        require(setupMemory.live == 0, "failed setup reclaimed with its builder");
    }
    for (std::size_t fail = 0; fail < resultAllocations; ++fail) {
        rgn_tests::TrackingResource setupMemory, resultMemory;
        resultMemory.successfulLimit = fail;
        WorkBudget setup{credits}, runtime{credits};
        NavigationProfileBuilder builder(source, {2, 1}, {3, 1}, composeLimits, setup, setupMemory);
        configure(builder);
        const auto result = builder.build(limits, runtime, resultMemory);
        require(result.status == ConfigurationStatus::allocationFailure && !result.profile
                    && resultMemory.live == 0,
                "each result allocation fault retires both snapshots atomically");
    }
    for (unsigned category = 0; category < 6; ++category) {
        rgn_tests::TrackingResource setupMemory, resultMemory;
        auto resources = composeLimits;
        resources.maximumBytes = measured.peakBytes;
        std::uint64_t setupCredits = measured.work, runtimeCredits = runtimeWork;
        auto resolveLimits = limits;
        if (category == 0)
            --resources.maximumBytes;
        if (category == 1)
            resources.maximumKeyBytes = measured.keyBytes - 1;
        if (category == 2)
            resources.maximumPasses = measured.passes - 1;
        if (category == 3)
            --setupCredits;
        if (category == 4)
            --runtimeCredits;
        if (category == 5)
            resolveLimits.maximumFollowingBytes = followingBytes - 1;
        WorkBudget setup{setupCredits}, runtime{runtimeCredits};
        NavigationProfileBuilder builder(source, {2, 1}, {3, 1}, resources, setup, setupMemory);
        configure(builder);
        const auto result = builder.build(resolveLimits, runtime, resultMemory);
        require(!result.profile && resultMemory.live == 0,
                "tight memory/work/collection bounds refuse atomically");
        const auto expected = category == 1   ? ConfigurationStatus::keyLimit
                              : category == 2 ? ConfigurationStatus::collectionLimit
                              : category == 3 || category == 4 ? ConfigurationStatus::workLimit
                                                               : ConfigurationStatus::memoryLimit;
        require(result.status == expected, "the original resource cause is preserved");
    }
    {
        rgn_tests::TrackingResource setupMemory, resultMemory;
        WorkBudget setup{measured.work}, runtime{runtimeWork};
        auto exact = composeLimits;
        exact.maximumBytes = measured.peakBytes;
        exact.maximumKeyBytes = measured.keyBytes;
        exact.maximumPasses = measured.passes;
        auto resources = limits;
        resources.maximumFollowingBytes = followingBytes;
        NavigationProfileBuilder builder(source, {2, 1}, {3, 1}, exact, setup, setupMemory);
        configure(builder);
        require(bool(builder.build(resources, runtime, resultMemory).profile),
                "exact admitted boundaries succeed");
    }
    {
        HookMemory memory;
        rgn_tests::TrackingResource resultMemory;
        WorkBudget setup{credits}, runtime{credits};
        NavigationProfileBuilder builder(source, {2, 1}, {3, 1}, composeLimits, setup, memory);
        memory.hook = [&] { builder.routing().search("host.nested", searchLimits); };
        memory.armed = true;
        builder.routing().search(std::string(120, 's'), searchLimits);
        require(builder.build(limits, runtime, resultMemory).status
                    == ConfigurationStatus::invalidSettings,
                "allocator reentrance cannot edit a partially updated composition");
    }
    {
        rgn_tests::TrackingResource setupMemory, resultMemory;
        WorkBudget setup{credits}, runtime{credits};
        NavigationProfileBuilder builder(source, {2, 1}, {3, 1}, composeLimits, setup, setupMemory);
        configure(builder);
        require(!setup.consume(std::numeric_limits<std::uint64_t>::max()),
                "inject latched setup exhaustion");
        require(builder.build(limits, runtime, resultMemory).status
                        == ConfigurationStatus::workLimit
                    && !resultMemory.live,
                "a new terminal grant cannot hide exhausted setup work");
    }
}
void consumers() {
    rgn_tests::GroundScene scene;
    rgn_tests::TrackingResource memory;
    WorkBudget work{credits};
    SearchRegistry search;
    for (auto key : {searchAlgorithms::aStar, searchAlgorithms::dijkstra}) {
        std::optional<NavigationProfile> profile;
        {
            NavigationOverrides sections;
            sections.checks = settings().checks;
            sections.execution = settings().execution;
            NavigationProfileBuilder builder(capturedProfile(sections, work, memory),
                                             {2, 1},
                                             {3, 1},
                                             composeLimits,
                                             work,
                                             memory);
            builder.routing()
                .search(key, searchLimits)
                .end()
                .smoothing(smoothingSettings())
                .then(smoothingAlgorithms::greedyShortcut)
                .then(smoothingAlgorithms::catmullRom)
                .then(smoothingAlgorithms::gradientDescent)
                .then(smoothingAlgorithms::naturalCubic)
                .end()
                .steering(localSettings())
                .recipe(recipe(work, memory))
                .end();
            profile = std::move(builder.build(limits, work, memory).profile);
        }
        require(bool(profile), "native fluent profile");
        require(profile->configuration.origins().execution == ConfigurationOrigin::profile
                    && profile->configuration.origins().checks == ConfigurationOrigin::profile
                    && profile->configuration.origins().sequence == ConfigurationOrigin::common,
                "Ground/Volume consumers preserve captured and inherited section origins");
        auto planned = NavigationBuilder()
                           .body({1}, scene.host)
                           .configuration(profile->configuration)
                           .search(search)
                           .movements(scene.choices)
                           .ground(*scene.mesh, scene.host, {.75, 1}, {1000, 1 << 22})
                           .build({{1, 0, 0}, {}, MovementSupport{1}, 0},
                                  {{7, 0, 0}, {}, MovementSupport{2}, 0},
                                  {20, 1},
                                  work,
                                  memory);
        require(bool(planned.plan), "real selected Ground search");
        auto configuration = profile->configuration;
        profile.reset();
        for (unsigned i = 0; i < 10000 && planned.plan->report().phase == NavigationPhase::planning;
             ++i)
            planned.plan->advance(64);
        require(planned.plan->prepared(), "Ground movement physically prepared");
        std::array<std::shared_ptr<const MovementModel>, 3> models;
        for (std::size_t i = 0; i < models.size(); ++i)
            models[i] = scene.choices[i].model;
        SmoothingRegistry smoothing;
        const auto original = planned.plan->prepared();
        const auto denied = planned.plan->smooth(
            smoothing, {{21, 1}, models, {}, original->revision()}, {22, 1}, work);
        require(!denied.accepted() && denied.report.status == MovementStatus::unsupported
                    && planned.plan->prepared() == original,
                "the DSL never grants reshape permission to curve algorithms");
        const auto result = planned.plan->smooth(
            smoothing, {{21, 1}, models, {}, original->revision(), true}, {22, 1}, work);
        require(
            result.accepted() && result.report.statistics.completedPasses == 4,
            "four registered passes consume the fluent order with explicit host reshape permission");
        rgn_tests::BoxVolumeGeometry geometry;
        rgn_tests::BoxWorld world;
        world.field = {0, -10, 0};
        world.shape = studio::simulation::BodyBoxes({.2, .2, .2});
        auto volume =
            SparseVolumeBuilder().build(geometry,
                                        {rgn_tests::box({0, 0, 0}, {16, 16, 16}), {}, {30, 1}},
                                        VolumeSettings(3),
                                        {1 << 20, 1 << 22, 1 << 20},
                                        work,
                                        memory);
        auto description =
            studio::simulation::demonstration::dashing({100, 100, 100, 10}, {1, 0, 0});
        description.endpoints = EndpointSupport::forbidden;
        description.maximumControlAcceleration = 100;
        auto model = MovementBuilder(description).build({31, 1}).model;
        const std::array<double, 1> durations{2};
        const std::array<MovementChoice, 1> choices{{{model, 100, durations}}};
        const std::array<VolumeMovementVariant, 1> variants{{{{}, 0}}};
        require(bool(volume.volume), "Volume fixture");
        auto airborne =
            NavigationBuilder()
                .body({1}, world)
                .configuration(configuration)
                .search(search)
                .movements(choices)
                .volume(*volume.volume, variants, {1 << 20, 1 << 20, 1024})
                .build({{2, 4, 4}, {}, {}, 0}, {{14, 4, 4}, {}, {}, 0}, {40, 1}, work, memory);
        require(bool(airborne.plan), "Volume uses the same native fluent profile");
        for (unsigned i = 0;
             i < 10000 && airborne.plan->report().phase == NavigationPhase::planning;
             ++i)
            airborne.plan->advance(64);
        require(airborne.plan->prepared(), "Volume search and body preparation succeed");
        const std::array<std::shared_ptr<const MovementModel>, 1> airborneModels{model};
        const auto air = airborne.plan->smooth(
            smoothing,
            {{41, 1}, airborneModels, {}, airborne.plan->prepared()->revision(), true},
            {42, 1},
            work);
        require(air.accepted() && air.report.statistics.completedPasses == 4,
                "the four real passes preserve the Volume physical contract under gravity");
    }
    // Custom extensions are selected by the same chain, never by hard-coded names.
    auto source = input(work, memory);
    NavigationProfileBuilder extensions(source, {2, 1}, {3, 1}, composeLimits, work, memory);
    extensions.smoothing(smoothingSettings()).then("host.first").then("host.second").end();
    auto extensionProfile = extensions.build(limits, work, memory);
    auto traced = NavigationBuilder()
                      .body({1}, scene.host)
                      .configuration(extensionProfile.profile->configuration)
                      .search(search)
                      .movements(scene.choices)
                      .ground(*scene.mesh, scene.host, {.75, 1}, {1000, 1 << 22})
                      .build({{1, 0, 0}, {}, MovementSupport{1}, 0},
                             {{7, 0, 0}, {}, MovementSupport{2}, 0},
                             {50, 1},
                             work,
                             memory);
    require(bool(traced.plan), "extension chain plans");
    for (unsigned i = 0; i < 10000 && traced.plan->report().phase == NavigationPhase::planning; ++i)
        traced.plan->advance(64);
    require(traced.plan->prepared(), "extension chain has a real prepared input");
    SmoothingRegistry custom;
    std::array<unsigned, 2> order{};
    std::size_t index{};
    const auto record = [&](unsigned value) {
        return [&, value](SmoothingPass& pass, WorkContext& context) {
            if (!context.work.consume(1))
                return MovementStatus::workLimit;
            require(index < order.size(), "one invocation per configured pass");
            order[index++] = value;
            while (pass.position() < pass.phases().size()) {
                const auto status = pass.keep();
                if (status != MovementStatus::ready)
                    return status;
            }
            return MovementStatus::ready;
        };
    };
    require(custom.add("host.first", record(1)) && custom.add("host.second", record(2)),
            "host pass registry");
    std::array<std::shared_ptr<const MovementModel>, 3> models;
    for (std::size_t i = 0; i < models.size(); ++i)
        models[i] = scene.choices[i].model;
    auto ordered = traced.plan->smooth(
        custom, {{51, 1}, models, {}, traced.plan->prepared()->revision()}, {52, 1}, work);
    require(ordered.accepted() && index == 2 && order == std::array<unsigned, 2>{1, 2},
            "the same fluent chain invokes host extensions in the actual declared order");
    NavigationProfileBuilder unknown(source, {2, 1}, {3, 1}, composeLimits, work, memory);
    unknown.routing().search("host.missing", searchLimits);
    auto configured = unknown.build(limits, work, memory);
    require(bool(configured.profile), "setup does not pretend to validate registry availability");
    auto rejected = NavigationBuilder()
                        .body({1}, scene.host)
                        .configuration(configured.profile->configuration)
                        .search(search)
                        .movements(scene.choices)
                        .ground(*scene.mesh, scene.host, {.75, 1}, {1000, 1 << 22})
                        .build({{1, 0, 0}, {}, MovementSupport{1}, 0},
                               {{7, 0, 0}, {}, MovementSupport{2}, 0},
                               {20, 1},
                               work,
                               memory);
    require(!rejected.plan, "unknown search explicitly rejected by its real registry");
}
constexpr NavigationCompositionLimits followingComposeLimits{4096, 8, 65536, 8};
const std::array<double, 3> followingWeights{1, .5, 0};
PathFollowingSettings followingParameters() {
    return {"", 1, 1000, 8, 8, 32, 8, 512, 65536};
}
void configureFollowing(NavigationProfileBuilder& builder) {
    builder.steering(localSettings())
        .end()
        .following(followingParameters(), 65536)
        .linear(steeringAlgorithms::seek)
        .weights(followingWeights)
        .guideRecovery(2)
        .end();
}
void capturedLookAhead() {
    rgn_tests::TrackingResource memory;
    for (unsigned layer = 0; layer < 3; ++layer) {
        WorkBudget work(credits);
        auto common = settings();
        common.steering = localSettings();
        auto selection = followingParameters();
        selection.strategy = steeringAlgorithms::seek;
        selection.adaptive = AdaptiveFollowingSettings{.25, .6, 8};
        NavigationFollowingSettings follow{selection, followingWeights, 65536};
        NavigationOverrides changes;
        changes.following = follow;
        NavigationConfigurationBuilder builder;
        if (!layer)
            common.following = follow;
        else if (layer == 1)
            builder.profile(changes, {2, 1});
        else
            builder.request(changes, {4, 1});
        auto captured = builder.common(common, {1, 1})
                            .requestPolicy(allowed)
                            .capture(captureLimits, work, memory);
        require(bool(captured.input), "capture adaptive following");
        auto resolved = captured.input->resolve({3, 1}, limits, work, memory);
        require(resolved.configuration && resolved.configuration->values().following,
                "resolve captured following");
        const auto& adaptive = resolved.configuration->values().following->selection.adaptive;
        require(adaptive && adaptive->minimumLookAheadDistance == .25
                    && adaptive->lookAheadTime == .6 && adaptive->maximumLateralAcceleration == 8,
                "capture must preserve adaptive following at every layer");
    }
}
void followingValues() {
    capturedLookAhead();
    rgn_tests::TrackingResource memory;
    WorkBudget capture(credits), setup(credits), terminal(credits);
    NavigationProfileBuilder builder(
        input(capture, memory), {2, 1}, {3, 1}, followingComposeLimits, setup, memory);
    configureFollowing(builder);
    builder.routing().repair(searchAlgorithms::dStarLite, {65536, 32}, {5, 1});
    auto result = builder.build(limits, terminal, memory);
    require(result.profile && result.profile->repair, "fluent following snapshots");
    const auto& value = *result.profile->configuration.values().following;
    require(value.selection.strategy == steeringAlgorithms::seek && value.weights.size() == 3
                && value.weights[1] == .5 && value.selection.maximumRecoveryPhases == 2
                && value.maximumPolicyBytes == 65536,
            "owned following values reach the common resolver");
    require(result.profile->configuration.origins().following == ConfigurationOrigin::profile
                && result.profile->repair->followingStatistics().sharedTable,
            "whole section origin and shared repair table");
    require(builder.compositionStatistics().followingWeights == 3,
            "weights measured separately from passes");
    auto steering = localSettings();
    steering.facing = SteeringFacingSettings{1, 4, 8};
    NavigationProfileBuilder oriented(
        input(capture, memory), {2, 2}, {3, 2}, followingComposeLimits, setup, memory);
    auto parameters = followingParameters();
    parameters.lookAheadDistance = 0;
    parameters.maximumLookAheadPhases = 0;
    std::string radial(steeringAlgorithms::seek), facing(steeringAlgorithms::faceTarget);
    oriented.steering(steering).end().following(parameters, 65536).axes({radial, {}, facing}).end();
    radial.assign("changed");
    facing.clear();
    auto axes = oriented.build(limits, terminal, memory);
    require(axes.profile
                && axes.profile->configuration.values().following->oriented->radial
                       == steeringAlgorithms::seek
                && axes.profile->configuration.values().following->oriented->facing
                       == steeringAlgorithms::faceTarget,
            "oriented axis keys owned even without a linear strategy");
}
void followingOwnership() {
    rgn_tests::TrackingResource outputMemory;
    WorkBudget terminal(credits);
    std::optional<NavigationProfile> result;
    {
        rgn_tests::TrackingResource setupMemory;
        {
            WorkBudget capture(credits), setup(credits);
            NavigationProfileBuilder builder(input(capture, setupMemory),
                                             {2, 1},
                                             {3, 1},
                                             followingComposeLimits,
                                             setup,
                                             setupMemory);
            std::vector<double> weights{1, .5, 0};
            std::string key(steeringAlgorithms::seek);
            builder.steering(localSettings())
                .end()
                .following(followingParameters(), 65536)
                .linear(key)
                .weights(weights)
                .guideRecovery(1);
            key.clear();
            weights.assign(128, -1);
            weights.clear();
            weights.shrink_to_fit();
            result = std::move(builder.build(limits, terminal, outputMemory).profile);
        }
        require(result && setupMemory.live == 0,
                "published following owns data beyond setup PMR and temporaries");
    }
    require(result->configuration.values().following->weights[1] == .5
                && result->configuration.values().following->selection.strategy
                       == steeringAlgorithms::seek,
            "no source key or weight span survives in the result");
}
void followingValidity() {
    rgn_tests::TrackingResource memory;
    WorkBudget capture(credits), setup(credits), terminal(credits);
    auto source = input(capture, memory);
    for (unsigned fault = 0; fault < 5; ++fault) {
        NavigationProfileBuilder builder(
            source, {2, 1}, {3, 1}, followingComposeLimits, setup, memory);
        builder.steering(localSettings());
        auto parameters = followingParameters();
        if (fault == 0)
            parameters.strategy = std::string(steeringAlgorithms::seek);
        auto chain = builder.following(parameters, 65536);
        chain.linear(steeringAlgorithms::seek).weights(followingWeights);
        if (fault == 1)
            chain.weights(followingWeights);
        if (fault == 2)
            chain.linear(steeringAlgorithms::seek);
        if (fault == 3)
            builder.following(followingParameters(), 65536);
        if (fault == 4)
            chain.guideRecovery(1).axes({{}, {}, steeringAlgorithms::faceTarget});
        require(builder.build(limits, terminal, memory).status
                    == ConfigurationStatus::invalidSettings,
                "duplicate/misconfigured following input never publishes a profile");
    }
    NavigationProfileBuilder invalid(source, {2, 1}, {3, 1}, followingComposeLimits, setup, memory);
    const std::array<double, 2> unordered{.25, .5};
    invalid.steering(localSettings())
        .end()
        .following(followingParameters(), 65536)
        .linear(steeringAlgorithms::seek)
        .weights(unordered);
    require(invalid.build(limits, terminal, memory).status == ConfigurationStatus::invalidSettings,
            "canonical native weight validation not duplicated or bypassed");
    auto deniedInput = input(capture, memory, {});
    NavigationProfileBuilder denied(
        deniedInput, {2, 1}, {3, 1}, followingComposeLimits, setup, memory);
    configureFollowing(denied);
    auto profile = denied.build(limits, terminal, memory);
    require(bool(profile.profile),
            "trusted profile section is distinct from future request permission");
    NavigationOverrides changes;
    changes.following = profile.profile->configuration.values().following;
    require(profile.profile->request({changes, {6, 1}}, limits, terminal, memory).status
                == ConfigurationStatus::forbiddenOverride,
            "following chain never grants request replacement permission");
}
void followingResources() {
    rgn_tests::TrackingResource memory;
    WorkBudget capture(credits);
    auto source = input(capture, memory);
    auto run = [&](NavigationCompositionLimits caps,
                   std::uint64_t setupCredits,
                   std::uint64_t terminalCredits,
                   NavigationResolutionLimits outputCaps) {
        WorkBudget setup(setupCredits), terminal(terminalCredits);
        NavigationProfileBuilder builder(source, {2, 1}, {3, 1}, caps, setup, memory);
        configureFollowing(builder);
        const auto statistics = builder.compositionStatistics();
        auto result = builder.build(outputCaps, terminal, memory);
        return std::tuple{std::move(result), statistics, terminal.used()};
    };
    auto [measured, statistics, terminalWork] =
        run(followingComposeLimits, credits, credits, limits);
    require(bool(measured.profile), "following resource baseline");
    auto exact = followingComposeLimits;
    exact.maximumBytes = statistics.peakBytes;
    exact.maximumKeyBytes = statistics.keyBytes;
    exact.maximumFollowingWeights = statistics.followingWeights;
    auto output = limits;
    output.maximumFollowingBytes = measured.memory.followingPeakBytes;
    auto [pass, same, used] = run(exact, statistics.work, terminalWork, output);
    require(pass.profile && used == terminalWork && same.peakBytes == statistics.peakBytes,
            "setup/output bytes, key/weight counts and both work grants exact");
    for (unsigned fault = 0; fault < 6; ++fault) {
        auto cap = exact;
        auto out = output;
        auto setupWork = statistics.work, runtimeWork = terminalWork;
        if (fault == 0)
            --cap.maximumBytes;
        if (fault == 1)
            --cap.maximumKeyBytes;
        if (fault == 2)
            --cap.maximumFollowingWeights;
        if (fault == 3)
            --setupWork;
        if (fault == 4)
            --runtimeWork;
        if (fault == 5)
            --out.maximumFollowingBytes;
        auto [refused, ignored, spent] = run(cap, setupWork, runtimeWork, out);
        require(!refused.profile
                    && (refused.status == ConfigurationStatus::memoryLimit
                        || refused.status == ConfigurationStatus::keyLimit
                        || refused.status == ConfigurationStatus::collectionLimit
                        || refused.status == ConfigurationStatus::workLimit),
                "each insufficient public resource refuses atomically");
    }
    std::printf(
        "fluent following setupWork=%llu setupPeak=%zu terminalWork=%llu followingPeak=%zu\n",
        static_cast<unsigned long long>(statistics.work),
        statistics.peakBytes,
        static_cast<unsigned long long>(terminalWork),
        measured.memory.followingPeakBytes);
}

}
namespace rgn_tests {
void profilePresets(std::size_t rounds, bool compact) {
    require(!compact, "explicit witness");
    auto common = settings();
    common.steering = localSettings();
    common.smoothing = smoothingSettings();
    common.smoothing->strategy = smoothingAlgorithms::greedyShortcut;
    auto selection = followingParameters();
    selection.strategy = steeringAlgorithms::seek;
    selection.adaptive = AdaptiveFollowingSettings{.25, .6, 8};
    common.following = NavigationFollowingSettings{selection, followingWeights, 65536};
    const auto start = std::chrono::steady_clock::now();
    std::size_t peak{}, live{}, allocations{}, checksum{};
    std::uint64_t used{};
    for (std::size_t i = 0; i < rounds; ++i) {
        for (unsigned mode = 0; mode < 6; ++mode) {
            TrackingResource memory;
            WorkBudget work(credits);
            {
                NavigationOverrides changes;
                switch (mode) {
                    case 1:
                        changes.smoothing = common.smoothing;
                        changes.smoothing->maximumAttempts = 4;
                        break;
                    case 2:
                        changes.execution = common.execution;
                        changes.execution->positionTolerance = 5e-7;
                        changes.execution->velocityTolerance = 4e-7;
                        changes.execution->timeTolerance = 3e-7;
                        break;
                    case 3:
                        changes.smoothing = common.smoothing;
                        changes.smoothing->strategy = smoothingAlgorithms::adaptiveComfort;
                        break;
                    case 4:
                        changes.routePreference =
                            MovementRoutePreference{MovementRouteMode::fastest};
                        break;
                    case 5:
                        changes.search = common.search;
                        changes.search->maximumBytes = 2 << 20;
                        changes.sequence = MovementSequenceLimits{256, 2 << 20, 1 << 19};
                        changes.maximumPathBytes = 1 << 19;
                        break;
                }
                auto captured = NavigationConfigurationBuilder()
                                    .common(common, {1, 1})
                                    .requestPolicy(allowed)
                                    .profile(changes, {2, 1})
                                    .capture(captureLimits, work, memory);
                require(bool(captured.input), "preset capture");
                NavigationProfileBuilder builder(
                    std::move(*captured.input), {2, 1}, {3, 1}, composeLimits, work, memory);
                auto result = builder.build(limits, work, memory);
                require(bool(result.profile), "preset build");
                const auto& values = result.profile->configuration.values();
                checksum += values.smoothing->maximumAttempts + values.smoothing->strategy.size()
                            + values.routePreference.has_value() + values.maximumPathBytes
                            + (values.execution.timeTolerance < 1e-6);
                peak = std::max(peak, memory.peak);
                live = std::max(live, memory.live);
                allocations += memory.allocations;
                used += work.used();
            }
            require(!memory.live, "preset setup retired");
        }
    }
    const auto elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(
                             std::chrono::steady_clock::now() - start)
                             .count();
    std::printf("profiles=%zu ns=%lld peak=%zu live=%zu allocations=%zu work=%llu checksum=%zu\n",
                rounds * 6,
                static_cast<long long>(elapsed),
                peak,
                live,
                allocations,
                static_cast<unsigned long long>(used),
                checksum);
}
void profileFluent(std::string_view category) {
    if (category == "composition")
        composition();
    else if (category == "lifetime")
        lifetime();
    else if (category == "permissions")
        permissions();
    else if (category == "resources")
        resources();
    else if (category == "consumers")
        consumers();
    else
        require(false, "unknown fluent category");
    std::printf(
        "native profile fluent %.*s: passed\n", static_cast<int>(category.size()), category.data());
}
}

namespace rgn_tests {
void profileFollowing(std::string_view category) {
    if (category == "values")
        followingValues();
    else if (category == "ownership")
        followingOwnership();
    else if (category == "validity")
        followingValidity();
    else if (category == "resources")
        followingResources();
    else
        require(false, "unknown fluent following category");
    std::printf("native following chain %.*s: passed\n",
                static_cast<int>(category.size()),
                category.data());
}
}

namespace {
NavigationProfile
repairRoot(WorkBudget& work, std::pmr::memory_resource& memory, bool profile = true) {
    NavigationProfileBuilder builder(
        input(work, memory), {2, 1}, {3, 1}, composeLimits, work, memory);
    builder.routing().commonRepair("host.common", {65536, 128}, {5, 1});
    if (profile)
        builder.routing().repair("host.profile", {65536, 128}, {6, 1});
    auto root = builder.build(limits, work, memory);
    require(bool(root.profile), "layered repair root");
    return std::move(*root.profile);
}
void repairValues() {
    rgn_tests::TrackingResource memory;
    WorkBudget work{credits};
    const NavigationOverrides empty;
    for (bool selected : {false, true}) {
        auto root = repairRoot(work, memory, selected);
        const auto expected = selected ? ConfigurationOrigin::profile : ConfigurationOrigin::common;
        require(root.repairProvenance && root.repairProvenance->origin == expected
                    && root.repairProvenance->revision == SourceRevision{selected ? 6U : 5U, 1}
                    && root.configuration.values().strategy == searchAlgorithms::aStar
                    && root.repair->values().strategy == (selected ? "host.profile" : "host.common")
                    && root.repair->origins().strategy == ConfigurationOrigin::request,
                "external selection lineage is distinct from internal snapshot derivation");
        auto inherited = root.request(
            {empty, {7, 1}, NavigationRepairRequest{{8, 1}, {}}}, limits, work, memory);
        require(inherited.profile && inherited.profile->repairProvenance->origin == expected
                    && inherited.profile->repairProvenance->revision
                           == root.repairProvenance->revision
                    && inherited.profile->repair->provenance().effective == SourceRevision{8, 1},
                "request publication inherits selection lineage, not its old publication revision");
        auto chosen = root.request(
            {empty,
             {7, 1},
             NavigationRepairRequest{{8, 1}, NavigationRepairOverride{"host.request", {0, 0}}}},
            limits,
            work,
            memory);
        require(chosen.profile
                    && chosen.profile->repairProvenance->origin == ConfigurationOrigin::request
                    && chosen.profile->repairProvenance->revision == SourceRevision{8, 1}
                    && chosen.profile->repair->values().strategy == "host.request"
                    && chosen.profile->configuration.values().strategy == searchAlgorithms::aStar
                    && chosen.profile->repair->values().incremental->maximumScratchBytes == 0
                    && chosen.profile->repair->values().incremental->maximumChangedStates == 0,
                "explicit whole request choice keeps literal zero resources and ordinary search");
    }
    NavigationProfileBuilder legacy;
    auto source = NavigationConfigurationBuilder()
                      .common(settings(), {1, 1})
                      .requestPolicy(allowed)
                      .resolve({3, 1}, limits, work, memory);
    auto root = legacy.configuration(*source.configuration)
                    .commonRepair({"host.common", {0, 0}, {5, 1}})
                    .repair({"host.profile", {1, 2}, {6, 1}})
                    .build(limits, work, memory);
    require(root.profile && root.profile->repairProvenance->origin == ConfigurationOrigin::profile
                && root.profile->repair->values().strategy == "host.profile",
            "legacy and fluent builders resolve the same two roles");
}
void repairContracts() {
    rgn_tests::TrackingResource memory;
    WorkBudget work{credits};
    for (unsigned invalid = 0; invalid < 4; ++invalid) {
        NavigationProfileBuilder builder(
            input(work, memory), {2, 1}, {3, 1}, composeLimits, work, memory);
        builder.routing().commonRepair(invalid == 0 ? "" : "common",
                                       {0, 0},
                                       invalid == 1   ? SourceRevision{}
                                       : invalid == 2 ? SourceRevision{3, 1}
                                                      : SourceRevision{5, 1});
        builder.routing().repair(
            "profile", {0, 0}, invalid == 3 ? SourceRevision{} : SourceRevision{6, 1});
        const auto refused = builder.build(limits, work, memory);
        require(refused.status == ConfigurationStatus::invalidSettings && !refused.profile,
                "invalid supplied declaration is not hidden by an overriding selection");
    }
    NavigationProfileBuilder denied(
        input(work, memory, {}), {2, 1}, {3, 1}, composeLimits, work, memory);
    denied.routing().commonRepair("common", {0, 0}, {5, 1});
    require(denied.build(limits, work, memory).status == ConfigurationStatus::forbiddenOverride,
            "common repair never grants the internal strategy/incremental permissions");
    auto root = repairRoot(work, memory);
    const NavigationOverrides empty;
    auto refused =
        root.request({empty,
                      {7, 1},
                      NavigationRepairRequest{{6, 1}, NavigationRepairOverride{"request", {0, 0}}}},
                     limits,
                     work,
                     memory);
    require(!refused.profile && refused.status == ConfigurationStatus::invalidSettings
                && root.repairProvenance->origin == ConfigurationOrigin::profile,
            "bad request revisions publish no value and leave the root lineage intact");
    NavigationProfile manual{root.configuration, root.repair};
    auto inherited =
        manual.request({empty, {7, 1}, NavigationRepairRequest{{8, 1}, {}}}, limits, work, memory);
    require(inherited.profile && !inherited.profile->repairProvenance,
            "manual legacy values never acquire invented external lineage");
}
void repairResources() {
    rgn_tests::TrackingResource memory;
    WorkBudget capture{credits};
    auto source = input(capture, memory);
    const auto run = [&](NavigationCompositionLimits cap,
                         uint64_t setupCredits,
                         uint64_t runtimeCredits,
                         NavigationResolutionLimits out = limits) {
        WorkBudget setup{setupCredits}, runtime{runtimeCredits};
        NavigationProfileBuilder builder(source, {2, 1}, {3, 1}, cap, setup, memory);
        builder.routing()
            .commonRepair("host.common", {0, 0}, {5, 1})
            .repair("host.profile", {0, 0}, {6, 1});
        auto result = builder.build(out, runtime, memory);
        return std::tuple{std::move(result), builder.compositionStatistics(), runtime.used()};
    };
    auto [baseline, stats, spent] = run(composeLimits, credits, credits);
    require(baseline.profile && stats.keyBytes == 23, "all supplied repair key bytes are counted");
    auto cap = composeLimits;
    cap.maximumKeyBytes = stats.keyBytes;
    cap.maximumBytes = stats.peakBytes;
    auto [exact, ignored, work] = run(cap, stats.work, spent);
    require(bool(exact.profile), "original exact setup/work/byte grants pass");
    for (unsigned fault = 0; fault < 4; ++fault) {
        auto smaller = cap;
        auto setup = stats.work, runtime = spent;
        if (fault == 0)
            --smaller.maximumKeyBytes;
        if (fault == 1)
            --smaller.maximumBytes;
        if (fault == 2)
            --setup;
        if (fault == 3)
            --runtime;
        auto [failed, measured, used] = run(smaller, setup, runtime);
        require(!failed.profile
                    && (failed.status == ConfigurationStatus::keyLimit
                        || failed.status == ConfigurationStatus::memoryLimit
                        || failed.status == ConfigurationStatus::workLimit),
                "one less original resource refuses without publication");
    }
    NavigationProfileBuilder legacy;
    auto common = settings();
    auto ordinary = NavigationConfigurationBuilder()
                        .common(common, {1, 1})
                        .requestPolicy(allowed)
                        .resolve({3, 1}, limits, capture, memory);
    legacy.configuration(*ordinary.configuration)
        .commonRepair({std::string(64, 'c'), {0, 0}, {5, 1}})
        .repair({"profile", {0, 0}, {6, 1}});
    auto small = limits;
    small.maximumStrategyKeyLength = 63;
    require(legacy.build(small, capture, memory).status == ConfigurationStatus::keyLimit,
            "overridden common key still respects the resolution cap");
}
void repairLifetime() {
    rgn_tests::TrackingResource memory;
    WorkBudget work{credits};
    std::optional<NavigationProfile> retained;
    {
        auto source = input(work, memory);
        NavigationProfileBuilder builder(source, {2, 1}, {3, 1}, composeLimits, work, memory);
        std::string common(100, 'c'), profile(100, 'p');
        builder.routing()
            .commonRepair(common, {65536, 128}, {5, 1})
            .repair(profile, {65536, 128}, {6, 1});
        common.assign(100, 'x');
        profile.assign(100, 'x');
        auto built = builder.build(limits, work, memory);
        require(bool(built.profile), "long owned repair keys built");
        retained = *built.profile;
    }
    require(retained && retained->repair->values().strategy == std::string(100, 'p')
                && retained->repairProvenance->origin == ConfigurationOrigin::profile
                && retained->repairProvenance->revision == SourceRevision{6, 1},
            "published choice survives input, builder, result and original key destruction");
    auto copy = std::move(*retained);
    retained.reset();
    require(copy.repair->values().strategy == std::string(100, 'p'),
            "copy and move keep the immutable choice and its lineage");
}
void repairConsumers() {
    rgn_tests::GroundScene scene;
    rgn_tests::TrackingResource memory;
    WorkBudget work{credits};
    auto mesh = std::shared_ptr<GroundMesh>(std::move(scene.mesh));
    auto host = std::make_shared<rgn_tests::GroundSceneHost>(scene.host);
    auto builtins = std::make_shared<const IncrementalSearchRegistry>();
    auto registry = std::make_shared<IncrementalSearchRegistry>();
    std::array<unsigned, 3> invoked{};
    const std::array<std::string_view, 3> keys{"host.common", "host.profile", "host.request"};
    const std::array<std::string_view, 3> algorithms{
        searchAlgorithms::lpaStar, searchAlgorithms::dStarLite, searchAlgorithms::dStar};
    for (std::size_t i = 0; i < keys.size(); ++i)
        require(
            registry->add(
                std::string(keys[i]),
                [&, i, builtins](auto graph, auto request, auto cap, auto& grant, auto& upstream) {
                    ++invoked[i];
                    return std::move(
                        builtins
                            ->create(algorithms[i], std::move(graph), request, cap, grant, upstream)
                            .session);
                }),
            "real native registry factory");
    for (unsigned role = 0; role < 3; ++role) {
        auto root = repairRoot(work, memory, role != 0);
        if (role == 2) {
            const NavigationOverrides empty;
            auto request = root.request(
                {empty,
                 {7, 1},
                 NavigationRepairRequest{{8, 1}, NavigationRepairOverride{keys[2], {65536, 128}}}},
                limits,
                work,
                memory);
            require(bool(request.profile), "request repair profile selected");
            root = std::move(*request.profile);
        }
        auto planned = NavigationBuilder()
                           .body({1}, host)
                           .planning(host)
                           .configuration(*root.repair)
                           .search(registry)
                           .movements(scene.choices)
                           .ground(mesh, host, {.75, 1}, {1000, 1 << 22})
                           .buildSession({{1, 0, 0}, {}, MovementSupport{1}, 0},
                                         {{7, 0, 0}, {}, MovementSupport{2}, 0},
                                         {{20, role + 1}, {21, role + 1}, {22, role + 1}},
                                         work,
                                         memory);
        require(bool(planned.session), "layer selected on the real Ground provider");
        for (unsigned step = 0;
             step < 10000 && planned.session->report().phase == NavigationSessionPhase::planning;
             ++step)
            planned.session->advance(64);
        require(planned.session->prepared() && invoked[role] == 1,
                "chosen layer invokes its actual backend and prepares physical movement");
    }
    require(invoked == std::array<unsigned, 3>{1, 1, 1},
            "no implicit fallback or unused selected key");
}
}
namespace rgn_tests {
void profileRepairLayers(std::string_view category) {
    if (category == "values")
        repairValues();
    else if (category == "contracts")
        repairContracts();
    else if (category == "resources")
        repairResources();
    else if (category == "lifetime")
        repairLifetime();
    else if (category == "consumers")
        repairConsumers();
    else
        require(false, "unknown repair layer category");
}
}
