// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/navigation.h>
#include "support/ground_scene.h"
#include "support/volume_scene.h"
#include <array>
#include <cstdio>
#include <functional>
#include <stdexcept>

namespace {
using namespace rgn;
constexpr std::uint64_t credits = 100000000;
constexpr NavigationCaptureLimits captureLimits{8192, 16, 32, 32, 64, 1 << 20};
constexpr NavigationResolutionLimits resolutionLimits{512, {16, 8192, 64, 1 << 20}, 32, 1 << 20};
constexpr NavigationOverridePolicy allowed{
    true, true, true, true, true, true, true, true, true, true};
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
NavigationSettings settings() {
    return {std::string(searchAlgorithms::aStar),
            {10000, 20000, 4 << 20},
            {1 << 20, 1e-7, 1e-7},
            {256, 4 << 20, 1 << 20},
            {1e-6, 1e-6, 1e-6, .125, 1 << 16},
            1 << 20};
}
struct Fixture {
    NavigationSettings common = settings();
    NavigationOverrides profile, request;
    std::array<double, 3> weights{1, .5, 0};
    Fixture() {
        common.steering = SteeringSettings{10, 100, 0, 1, 4, 65536};
        common.smoothing = SmoothingSettings{"", 128, 32, 8, 32, 1 << 20, 1 << 20};
        common.smoothing->chain = {std::string(smoothingAlgorithms::greedyShortcut),
                                   std::string(smoothingAlgorithms::catmullRom)};
        common.smoothing->maximumPasses = 2;
        common.following = NavigationFollowingSettings{
            {std::string(steeringAlgorithms::seek), 1, 1000, 8, 8, 32, 8, 512, 65536},
            weights,
            65536};
        profile.execution = MovementExecutionSettings{.1, .2, .3, .25, 8192};
        request.maximumPathBytes = 0;
    }
    NavigationConfigurationBuilder builder() const {
        return NavigationConfigurationBuilder()
            .common(common, {1, 1})
            .profile(profile, {2, 1})
            .request(request, {3, 1})
            .requestPolicy(allowed);
    }
};
void layers() {
    rgn_tests::TrackingResource memory;
    WorkBudget work{credits};
    Fixture f;
    const auto direct = f.builder().resolve({4, 1}, resolutionLimits, work, memory);
    auto frozen = f.builder().capture(captureLimits, work, memory);
    require(direct.configuration && frozen.input, "both paths available");
    const SourceRevision commonRevision{10, 1};
    const SourceRevision profileRevision{11, 1};
    const auto commonSettings = settings();
    auto commonOnly = NavigationConfigurationBuilder()
                          .common(commonSettings, commonRevision)
                          .requestPolicy({})
                          .capture(captureLimits, work, memory);
    require(bool(commonOnly.input), "common configuration captured");
    const auto resolveProfile = [&](NavigationConfigurationInput input, SourceRevision revision) {
        return NavigationProfileBuilder(
                   std::move(input), revision, revision, {64, 8, 65536}, work, memory)
            .build(resolutionLimits, work, memory);
    };
    auto implicit = resolveProfile(*commonOnly.input, commonRevision);
    auto distinct = resolveProfile(*commonOnly.input, profileRevision);
    auto explicitLayer = NavigationConfigurationBuilder()
                             .common(commonSettings, commonRevision)
                             .profile({}, commonRevision)
                             .requestPolicy({})
                             .capture(captureLimits, work, memory);
    require(bool(explicitLayer.input), "explicit profile declaration captured");
    auto declared = resolveProfile(*explicitLayer.input, commonRevision);
    require(implicit.profile && !implicit.profile->configuration.provenance().profile,
            "empty implicit staging preserves common provenance");
    require(distinct.profile
                && distinct.profile->configuration.provenance().profile == profileRevision,
            "empty distinct revision retains its provenance");
    require(declared.profile
                && declared.profile->configuration.provenance().profile == commonRevision,
            "explicit declaration retains its provenance even at the same revision");
    f.common.strategy = "host.changed";
    f.profile.execution->maximumStep = 8;
    f.request.maximumPathBytes = 999;
    f.weights = {0, 0, 0};
    f.common.smoothing->chain.clear();
    f.common.following->selection.strategy = "host.changed";
    const auto result = frozen.input->resolve({4, 1}, resolutionLimits, work, memory);
    require(result.configuration
                && result.configuration->values().strategy
                       == direct.configuration->values().strategy
                && result.configuration->values().maximumPathBytes == 0
                && result.configuration->values().execution.maximumStep == .25
                && result.configuration->origins().execution == ConfigurationOrigin::profile
                && result.configuration->origins().path == ConfigurationOrigin::request
                && result.configuration->provenance().common == SourceRevision{1, 1}
                && result.configuration->provenance().profile == SourceRevision{2, 1}
                && result.configuration->provenance().request == SourceRevision{3, 1}
                && result.configuration->values().following->weights[1] == .5
                && result.configuration->values().following->selection.strategy
                       == steeringAlgorithms::seek
                && result.configuration->values().smoothing->chain
                       == direct.configuration->values().smoothing->chain,
            "layers, explicit zero, revisions and borrowed weights were captured");
    Fixture clean;
    auto denied = clean.builder().requestPolicy({}).capture(captureLimits, work, memory);
    require(denied.input
                && denied.input->resolve({4, 1}, resolutionLimits, work, memory).status
                       == ConfigurationStatus::forbiddenOverride,
            "capture is data ownership, never permission validation or escalation");
    auto invalid = settings();
    invalid.execution.maximumStep = 0;
    NavigationOverrides fix;
    fix.execution = settings().execution;
    auto invalidInput = NavigationConfigurationBuilder()
                            .common(invalid, {1, 1})
                            .profile(fix, {2, 1})
                            .requestPolicy({})
                            .capture(captureLimits, work, memory);
    require(invalidInput.input
                && invalidInput.input->resolve({4, 1}, resolutionLimits, work, memory).status
                       == ConfigurationStatus::invalidSettings,
            "a later valid section cannot mask invalid captured common settings");
}
void lifetime() {
    rgn_tests::TrackingResource memory;
    WorkBudget work{credits};
    std::optional<NavigationConfigurationInput> captured;
    {
        auto create = [&] {
            auto common = settings();
            common.strategy = std::string(160, 's');
            common.steering = SteeringSettings{10, 100, 0, 1, 4, 65536};
            common.steering->facing = SteeringFacingSettings{1, 2, 3};
            common.following =
                NavigationFollowingSettings{{"", 0, 1000, 0, 8, 32, 8, 512, 65536}, {}, 65536};
            const std::array<std::string, 3> axes{std::string(100, 'r'), "t", std::string(80, 'f')};
            common.following->oriented = PathSteeringAxes{axes[0], axes[1], axes[2], Vec3{0, 1, 0}};
            return NavigationConfigurationBuilder()
                .common(common, {1, 1})
                .requestPolicy({})
                .capture(captureLimits, work, memory);
        };
        auto source = create();
        require(bool(source.input), "local strings captured");
        auto copy = *source.input;
        captured = std::move(copy);
        require(copy.resolve({4, 1}, resolutionLimits, work, memory).status
                    == ConfigurationStatus::invalidSettings,
                "moved-from input rejects resolution");
    }
    auto first = captured->resolve({4, 1}, resolutionLimits, work, memory);
    auto second = captured->resolve({5, 1}, resolutionLimits, work, memory);
    require(
        first.configuration && second.configuration
            && first.configuration->values().strategy == std::string(160, 's')
            && first.configuration->values().following->oriented->radial == std::string(100, 'r')
            && first.configuration->values().following->oriented->tangential == "t"
            && first.configuration->values().following->oriented->facing == std::string(80, 'f'),
        "long and SSO keys survive source teardown and repeated independent resolutions");
    captured.reset();
    second.configuration.reset();
    require(first.configuration->values().following->oriented->facing == std::string(80, 'f'),
            "resolved result owns its own following keys after captured input closes");
    first.configuration.reset();
    require(memory.live == 0, "last input/result releases all owners");
    // A temporary record remains alive through the whole capture expression.
    auto temporary = NavigationConfigurationBuilder()
                         .common(settings(), {1, 1})
                         .requestPolicy({})
                         .capture(captureLimits, work, memory);
    require(temporary.input
                && temporary.input->resolve({2, 1}, resolutionLimits, work, memory).configuration,
            "temporary settings in the capture expression are safe");
}
NavigationConfigurationCapture movementInput(WorkBudget& work,
                                             std::pmr::memory_resource& memory,
                                             bool emptyRequest = false,
                                             NavigationCaptureLimits limits = captureLimits) {
    auto common = settings();
    const std::array<double, 3> durations{1, 2, 4};
    const std::array<MovementCatalogueInput, 1> entries{
        {{"h",
          {9, 1},
          rgn::studio::simulation::demonstration::dashing({100, 100, 100, 10}, {1, 0, 0}),
          {100, durations}}}};
    auto catalogue = MovementCatalogueBuilder().entries(entries).build(
        {10, 1}, resolutionLimits.movements, work, memory);
    require(bool(catalogue.catalogue), "host catalogue fixture");
    std::string key = "h";
    const std::array<std::string_view, 1> selected{key};
    const std::array<double, 2> profileDurations{2, 4};
    const std::array<MovementOverride, 1> profile{{{key,
                                                    {},
                                                    MovementObjectiveOverride{{2, 3, 7}, {9, 2}},
                                                    MovementGeneration{50, profileDurations}}}};
    const std::array<double, 1> requestDurations{4};
    const std::array<MovementOverride, 1> patches{{{key,
                                                    {},
                                                    MovementObjectiveOverride{{3, 4, 8}, {9, 3}},
                                                    MovementGeneration{40, requestDurations}}}};
    MovementRequestOverrides request{
        emptyRequest ? std::span<const std::string_view>{} : std::span(selected),
        emptyRequest ? std::span<const MovementOverride>{} : std::span(patches)};
    auto builder = NavigationConfigurationBuilder()
                       .common(common, {1, 1})
                       .requestPolicy({})
                       .movements(*catalogue.catalogue, selected, {2, 1}, profile)
                       .movementRequestPolicy({true, true, true})
                       .movementRequest(request, {3, 1});
    auto* previous = std::pmr::set_default_resource(std::pmr::null_memory_resource());
    auto captured = builder.capture(limits, work, memory);
    std::pmr::set_default_resource(previous);
    return captured;
}
void movements() {
    rgn_tests::TrackingResource memory;
    WorkBudget work{credits};
    {
        auto captured = movementInput(work, memory);
        require(captured.input && captured.statistics.movementItems == 4
                    && captured.statistics.durations == 3,
                "all selection and patch lists are counted");
        auto result = captured.input->resolve({4, 1}, resolutionLimits, work, memory);
        std::printf("captured movement resolution status=%u issue=%u\n",
                    static_cast<unsigned>(result.status),
                    static_cast<unsigned>(result.movementIssue));
        require(result.configuration && result.configuration->movementChoices().size() == 1
                    && result.configuration->movementChoices()[0].durations.size() == 1
                    && result.configuration->movementChoices()[0].durations[0] == 4
                    && result.configuration->movementChoices()[0].maximumDistance == 40
                    && result.configuration->movements()[0]
                               .entry->description()
                               ->objective.costPerSecond
                           == 3
                    && result.configuration->movements()[0].entry->description()->objective.priority
                           == 8
                    && result.configuration->movements()[0].origins.generation
                           == ConfigurationOrigin::request,
                "selection, keys, catalogue and both patch generations survive local teardown");
        auto empty = movementInput(work, memory, true);
        auto disabled = empty.input->resolve({4, 1}, resolutionLimits, work, memory);
        require(disabled.configuration && disabled.configuration->hasMovements()
                    && disabled.configuration->movementChoices().empty(),
                "explicit empty request selection remains distinct from inheritance");
        auto baseInput = NavigationConfigurationBuilder()
                             .base(*result.configuration)
                             .capture(captureLimits, work, memory);
        require(baseInput.input
                    && baseInput.input->resolve({5, 1}, resolutionLimits, work, memory).status
                           == ConfigurationStatus::invalidSettings,
                "captured request-derived base does not bypass provenance checks");
    }
    {
        const auto description =
            studio::simulation::demonstration::dashing({100, 100, 100, 10}, {1, 0, 0});
        const std::array<double, 1> durations{2};
        const std::array<MovementCatalogueInput, 1> entries{
            {{"h", {1, 1}, description, {100, durations}}}};
        auto catalogue = MovementCatalogueBuilder().entries(entries).build(
            {10, 1}, resolutionLimits.movements, work, memory);
        const std::array<std::string_view, 1> selected{"h"};
        for (const bool opaque : {false, true}) {
            auto model = MovementBuilder(description).build({2, 1});
            MovementDefinitionOverride replacement{
                {2, 1},
                opaque ? std::variant<MovementDescription, std::shared_ptr<const MovementModel>>(
                             model.model)
                       : std::variant<MovementDescription, std::shared_ptr<const MovementModel>>(
                             description)};
            std::array<MovementOverride, 1> patches{{{"h", replacement, {}, {}}}};
            auto input = NavigationConfigurationBuilder()
                             .common(settings(), {1, 1})
                             .requestPolicy({})
                             .movements(*catalogue.catalogue, selected, {2, 1}, patches)
                             .movementRequestPolicy({})
                             .capture(captureLimits, work, memory);
            patches[0].definition.reset();
            replacement.value = description;
            model.model.reset();
            auto result = input.input->resolve({4, 1}, resolutionLimits, work, memory);
            require(result.configuration
                        && result.configuration->movements()[0].entry->externalModel() == opaque
                        && result.configuration->movements()[0].entry->modelRevision()
                               == SourceRevision{2, 1},
                    "both fixed descriptions and shared opaque model definitions are captured");
            auto baseCapture = NavigationConfigurationBuilder()
                                   .base(*result.configuration)
                                   .capture(captureLimits, work, memory);
            result.configuration.reset();
            input.input.reset();
            require(baseCapture.input
                        && baseCapture.input->resolve({5, 1}, resolutionLimits, work, memory)
                               .configuration,
                    "captured resolved base retains its independent immutable table");
        }
    }
    require(memory.live == 0, "catalogue, model, duration and captured control owners reclaimed");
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
    Fixture f;
    f.profile.smoothing = f.request.smoothing = f.common.smoothing;
    f.profile.following = f.request.following = f.common.following;
    const auto builder = f.builder();
    std::size_t allocations{}, requiredBytes{};
    std::uint64_t requiredWork{};
    NavigationCaptureStatistics counts;
    {
        rgn_tests::TrackingResource memory;
        WorkBudget work{credits};
        const auto ready = builder.capture(captureLimits, work, memory);
        require(bool(ready.input), "resource fixture");
        allocations = memory.allocations;
        requiredBytes = ready.statistics.peakBytes;
        requiredWork = ready.statistics.work;
        counts = ready.statistics;
        std::printf(
            "capture work=%llu keys=%zu passes=%zu weights=%zu resident=%zu peak=%zu allocations=%zu\n",
            static_cast<unsigned long long>(requiredWork),
            counts.keyBytes,
            counts.passes,
            counts.weights,
            counts.residentBytes,
            counts.peakBytes,
            allocations);
        require(ready.statistics.residentBytes <= requiredBytes
                    && ready.statistics.quotaControlBytes > 0
                    && ready.statistics.captureControlBytes == 0,
                "new captured bytes and separate quota owner are explicit");
    }
    auto inputLimits = captureLimits;
    inputLimits.memory = NavigationCaptureMemory::copiedInputs;
    {
        rgn_tests::TrackingResource memory;
        WorkBudget work{credits};
        const auto ready = builder.capture(inputLimits, work, memory);
        require(ready.input && ready.statistics.captureControlBytes > 0
                    && ready.statistics.peakBytes > 0 && ready.statistics.peakBytes < requiredBytes
                    && ready.statistics.work == requiredWork,
                "copied inputs use the same work grant with fixed capture reported separately");
        inputLimits.maximumBytes = ready.statistics.peakBytes;
    }
    {
        rgn_tests::TrackingResource memory;
        WorkBudget work{credits};
        auto ready = builder.capture(inputLimits, work, memory);
        const auto refused = [&] {
            auto limits = inputLimits;
            --limits.maximumBytes;
            return builder.capture(limits, work, memory);
        }();
        require(ready.input && refused.status == ConfigurationStatus::memoryLimit && !refused.input
                    && refused.statistics.captureControlBytes > 0,
                "exact copied bytes are accepted; one less byte refuses publication");
        auto shared = *ready.input;
        ready.input.reset();
        require(bool(shared.resolve({4, 1}, resolutionLimits, work, memory).configuration),
                "shared capture keeps its PMR inputs alive when original handle is released");
    }
    for (std::size_t i = 0; i < allocations; ++i) {
        rgn_tests::TrackingResource memory;
        memory.successfulLimit = i;
        WorkBudget work{credits};
        const auto failed = builder.capture(captureLimits, work, memory);
        require(failed.status == ConfigurationStatus::allocationFailure && !failed.input
                    && memory.live == 0,
                "each allocation failure is atomic with no leaked captured input");
    }
    for (const bool exact : {false, true}) {
        rgn_tests::TrackingResource memory;
        WorkBudget work{exact ? requiredWork : requiredWork - 1};
        auto limits = captureLimits;
        limits.maximumBytes = requiredBytes;
        const auto result = builder.capture(limits, work, memory);
        require(exact ? bool(result.input)
                      : result.status == ConfigurationStatus::workLimit && !result.input
                            && memory.live == 0,
                "capture uses one cumulative grant without renewal");
    }
    for (unsigned category = 0; category < 4; ++category) {
        rgn_tests::TrackingResource memory;
        WorkBudget work{credits};
        auto limits = captureLimits;
        if (category == 0)
            limits.maximumBytes = requiredBytes - 1;
        if (category == 1)
            limits.maximumKeyBytes = counts.keyBytes - 1;
        if (category == 2)
            limits.maximumPasses = counts.passes - 1;
        if (category == 3)
            limits.maximumWeights = counts.weights - 1;
        const auto failed = builder.capture(limits, work, memory);
        const auto expected = category == 0   ? ConfigurationStatus::memoryLimit
                              : category == 1 ? ConfigurationStatus::keyLimit
                                              : ConfigurationStatus::collectionLimit;
        require(failed.status == expected && !failed.input && memory.live == 0,
                "aggregate capture limits apply before publication");
    }
    rgn_tests::TrackingResource memory;
    WorkBudget zero{0};
    require(builder.capture(captureLimits, zero, memory).status == ConfigurationStatus::workLimit
                && memory.allocations == 0,
            "zero grant allocates no capture");
    WorkBudget work{credits};
    auto ready = builder.capture(captureLimits, work, memory);
    WorkBudget shortTerminal{1};
    rgn_tests::TrackingResource terminalMemory;
    const auto refused =
        ready.input->resolve({4, 1}, resolutionLimits, shortTerminal, terminalMemory);
    require(refused.status == ConfigurationStatus::workLimit && !refused.configuration
                && terminalMemory.allocations == 0,
            "terminal key adaptation cannot silently renew capture or terminal work");
    for (const bool durations : {false, true}) {
        rgn_tests::TrackingResource trial;
        WorkBudget grant{credits};
        auto limits = captureLimits;
        if (durations)
            limits.maximumDurations = 2;
        else
            limits.maximumMovementItems = 3;
        const auto refused = movementInput(grant, trial, false, limits);
        require(refused.status == ConfigurationStatus::collectionLimit && !refused.input
                    && trial.live == 0,
                "both profile and request lists consume aggregate item/duration caps");
    }
    HookMemory hooked;
    auto mutableBuilder = f.builder();
    hooked.hook = [&] { mutableBuilder.requestPolicy({}); };
    hooked.armed = true;
    const auto nested = mutableBuilder.capture(captureLimits, work, hooked);
    require(nested.status == ConfigurationStatus::invalidSettings && !nested.input
                && hooked.tracked.live == 0,
            "allocator callback cannot mutate the source builder during capture");
}
void finish(NavigationPlan& plan) {
    for (unsigned i = 0; i < 10000 && plan.report().phase == NavigationPhase::planning; ++i)
        plan.advance(64);
    require(plan.report().phase == NavigationPhase::ready && plan.takeSequence(),
            "physically prepared plan");
}
void consumers() {
    WorkBudget work{credits};
    SearchRegistry registry;
    rgn_tests::GroundScene scene;
    std::optional<NavigationConfigurationInput> captured;
    {
        const std::array<std::string_view, 3> names{"one", "two", "three"};
        std::array<MovementCatalogueInput, 3> entries;
        for (std::size_t i = 0; i < entries.size(); ++i)
            entries[i] = {names[i],
                          scene.choices[i].model->revision(),
                          scene.choices[i].model,
                          {scene.choices[i].maximumDistance, scene.choices[i].durations}};
        auto catalogue = MovementCatalogueBuilder().entries(entries).build(
            {10, 1}, resolutionLimits.movements, work, scene.memory);
        auto input = NavigationConfigurationBuilder()
                         .common(settings(), {1, 1})
                         .requestPolicy({})
                         .movements(*catalogue.catalogue, names, {2, 1})
                         .movementRequestPolicy({})
                         .capture(captureLimits, work, scene.memory);
        require(bool(input.input), "Ground input captured from temporary settings/catalogue lists");
        captured = std::move(input.input);
    }
    auto groundConfig = captured->resolve({4, 1}, resolutionLimits, work, scene.memory);
    require(bool(groundConfig.configuration), "Ground input resolves after teardown");
    auto ground = NavigationBuilder()
                      .body({1}, scene.host)
                      .configuration(*groundConfig.configuration)
                      .search(registry)
                      .ground(*scene.mesh, scene.host, {.75, 1}, {1000, 1 << 22})
                      .build({{1, 0, 0}, {}, MovementSupport{1}, 0},
                             {{7, 0, 0}, {}, MovementSupport{2}, 0},
                             {20, 1},
                             work,
                             scene.memory);
    require(bool(ground.plan), "Ground owner consumes captured input");
    captured.reset();
    groundConfig.configuration.reset();
    finish(*ground.plan);
    rgn_tests::BoxVolumeGeometry geometry;
    rgn_tests::BoxWorld world;
    world.field = {0, -10, 0};
    world.shape = studio::simulation::BodyBoxes({.2, .2, .2});
    rgn_tests::TrackingResource memory;
    auto volume =
        SparseVolumeBuilder().build(geometry,
                                    {rgn_tests::box({0, 0, 0}, {16, 16, 16}), {}, {30, 1}},
                                    VolumeSettings(3),
                                    {1 << 20, 1 << 22, 1 << 20},
                                    work,
                                    memory);
    auto input = [&] {
        const std::array<double, 1> durations{2};
        auto description =
            studio::simulation::demonstration::dashing({100, 100, 100, 10}, {1, 0, 0});
        description.endpoints = EndpointSupport::forbidden;
        description.maximumControlAcceleration = 100;
        const std::array<MovementCatalogueInput, 1> entries{
            {{"host.air", {31, 1}, description, {100, durations}}}};
        auto catalogue = MovementCatalogueBuilder().entries(entries).build(
            {32, 1}, resolutionLimits.movements, work, memory);
        const std::array<std::string_view, 1> selected{"host.air"};
        return NavigationConfigurationBuilder()
            .common(settings(), {1, 1})
            .requestPolicy({})
            .movements(*catalogue.catalogue, selected, {2, 1})
            .movementRequestPolicy({})
            .capture(captureLimits, work, memory);
    }();
    auto configured = input.input->resolve({4, 1}, resolutionLimits, work, memory);
    require(volume.volume && configured.configuration, "Volume captured composition resolves");
    const std::array<VolumeMovementVariant, 1> variants{{{{}, 0}}};
    auto plan = NavigationBuilder()
                    .body({1}, world)
                    .configuration(*configured.configuration)
                    .search(registry)
                    .volume(*volume.volume, variants, {1 << 20, 1 << 20, 1024})
                    .build({{2, 4, 4}, {}, {}, 0}, {{14, 4, 4}, {}, {}, 0}, {40, 1}, work, memory);
    require(bool(plan.plan), "Volume owner consumes same captured composition contract");
    input.input.reset();
    configured.configuration.reset();
    finish(*plan.plan);
}
}
int main(int argc, char** argv) {
    try {
        require(argc == 2, "one capture category");
        const std::string_view category = argv[1];
        if (category == "layers")
            layers();
        else if (category == "lifetime")
            lifetime();
        else if (category == "movements")
            movements();
        else if (category == "resources")
            resources();
        else if (category == "consumers")
            consumers();
        else
            require(false, "unknown capture category");
        std::printf("configuration capture %s: passed\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "configuration capture: %s\n", error.what());
        return 1;
    }
}
