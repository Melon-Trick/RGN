// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/profile.h>
#include <rgn/navigation/navigation.h>
#include "support/ground_scene.h"
#include "support/volume_scene.h"
#include <array>
#include <cstdio>
#include <functional>
#include <limits>
#include <stdexcept>
#include <utility>
#include <type_traits>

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
static_assert(!temporaryRouting<NavigationProfileBuilder>
              && !temporarySmoothing<NavigationProfileBuilder>);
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
void composition() {
    rgn_tests::TrackingResource memory;
    WorkBudget work{credits};
    auto source = input(work, memory);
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
}
void permissions() {
    rgn_tests::TrackingResource memory;
    WorkBudget work{credits};
    auto source = input(work, memory, {});
    NavigationProfileBuilder denied(source, {2, 1}, {3, 1}, composeLimits, work, memory);
    configure(denied);
    require(denied.build(limits, work, memory).status == ConfigurationStatus::forbiddenOverride,
            "routing does not grant strategy/incremental request permissions for repair");
    NavigationProfileBuilder noRepair(source, {2, 1}, {3, 1}, composeLimits, work, memory);
    noRepair.routing().search(searchAlgorithms::dijkstra, searchLimits);
    require(bool(noRepair.build(limits, work, memory).profile),
            "initial trusted profile search is distinct from future request permission");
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
}
struct HookMemory final : std::pmr::memory_resource {
    rgn_tests::TrackingResource tracked;
    std::function<void()> hook;
    bool armed{};
    void* do_allocate(std::size_t bytes, std::size_t alignment) override {
        if (armed && hook) {
            armed = false;
            hook();
        }
        return tracked.allocate(bytes, alignment);
    }
    void do_deallocate(void* pointer, std::size_t bytes, std::size_t alignment) override {
        tracked.deallocate(pointer, bytes, alignment);
    }
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return &other == this;
    }
};
void resources() {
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
            NavigationProfileBuilder builder(
                input(work, memory), {2, 1}, {3, 1}, composeLimits, work, memory);
            builder.routing()
                .search(key, searchLimits)
                .end()
                .smoothing(smoothingSettings())
                .then(smoothingAlgorithms::greedyShortcut)
                .then(smoothingAlgorithms::catmullRom)
                .then(smoothingAlgorithms::gradientDescent)
                .then(smoothingAlgorithms::naturalCubic)
                .end();
            profile = std::move(builder.build(limits, work, memory).profile);
        }
        require(bool(profile), "native fluent profile");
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
}
namespace rgn_tests {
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
