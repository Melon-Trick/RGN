// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "support/profile_composition.h"
#include "support/ground_scene.h"
#include <rgn/navigation/navigation.h>
#include <chrono>
#include <cstdio>

namespace rgn_tests {
namespace {
using namespace profiles;
namespace np = rgn::navigationPresets;
constexpr std::array<NavigationPreset, 6> presets{
    np::Balanced{},
    np::Responsive{0},
    np::Precise{{5e-7, 4e-7, 3e-7}, {1e-8, 1e-8, 1e-8}},
    np::Natural{},
    np::Fastest{},
    np::LowMemory{2 << 20, 2 << 20, 1 << 19, 1 << 19}};

NavigationSettings presetDefaults() {
    auto common = settings();
    common.steering = localSettings();
    common.smoothing = smoothingSettings();
    common.smoothing->strategy = smoothingAlgorithms::greedyShortcut;
    auto selection = followingParameters();
    selection.strategy = steeringAlgorithms::seek;
    selection.adaptive = AdaptiveFollowingSettings{.25, .6, 8};
    common.following = NavigationFollowingSettings{selection, followingWeights, 65536};
    return common;
}

NavigationProfileBuild resolvePreset(const NavigationSettings& common,
                                     NavigationPreset preset,
                                     WorkBudget& work,
                                     rgn_tests::TrackingResource& memory,
                                     const NavigationOverrides* sections = nullptr,
                                     bool duplicate = false) {
    NavigationConfigurationBuilder capture;
    if (sections)
        capture.profile(*sections, {2, 1});
    auto snapshot =
        capture.common(common, {1, 1}).requestPolicy(allowed).capture(captureLimits, work, memory);
    require(bool(snapshot.input), "preset capture");
    NavigationProfileBuilder builder(
        std::move(*snapshot.input), {2, 1}, {3, 1}, composeLimits, work, memory);
    builder.preset(preset);
    if (duplicate)
        builder.preset(preset);
    return builder.build(limits, work, memory);
}

void presetContracts() {
    rgn_tests::TrackingResource memory;
    WorkBudget work(credits);
    auto common = presetDefaults();
    const auto rejects = [&](NavigationPreset value,
                             const NavigationOverrides* sections = nullptr,
                             bool duplicate = false) {
        auto result = resolvePreset(common, value, work, memory, sections, duplicate);
        require(!result.profile && result.status == ConfigurationStatus::invalidSettings,
                "invalid preset published");
    };
    rejects(np::Responsive{129});
    rejects(np::Precise{{2e-6, 1e-7, 1e-7}, {0, 0, 0}});
    rejects(np::Precise{{1e-7, 1e-7, 1e-7}, {0, 2e-7, 0}});
    rejects(np::Precise{{1e-7, 1e-7, 1e-7}, {0, 0, -1}});
    rejects(np::LowMemory{1, 1, 1, 2 << 20});
    rejects(np::Balanced{}, nullptr, true);
    NavigationOverrides changes;
    changes.execution = common.execution;
    rejects(presets[2], &changes);
    changes.routePreference = MovementRoutePreference{MovementRouteMode::fastest};
    rejects(np::Fastest{}, &changes);
    common.following->selection.adaptive.reset();
    rejects(np::Natural{});
    common.smoothing->strategy.clear();
    common.smoothing->chain = {std::string(smoothingAlgorithms::greedyShortcut),
                               std::string(smoothingAlgorithms::catmullRom)};
    auto limited = resolvePreset(common, np::Responsive{0}, work, memory, &changes);
    require(
        limited.profile && limited.profile->configuration.values().smoothing->maximumAttempts == 0
            && limited.profile->configuration.values().smoothing->chain == common.smoothing->chain,
        "responsive keeps the host chain, explicit zero and disjoint sections");
    common.smoothing.reset();
    rejects(np::Responsive{1});
    rejects(np::Natural{});
}

void presetGround() {
    rgn_tests::GroundScene scene;
    scene.walkTimes[0] = 1.5;
    SearchRegistry search;
    rgn_tests::TrackingResource memory;
    WorkBudget setup(credits);
    const auto common = presetDefaults();
    auto captured = NavigationConfigurationBuilder()
                        .common(common, {1, 1})
                        .requestPolicy(allowed)
                        .capture(captureLimits, setup, memory);
    require(bool(captured.input), "shared preset capture");
    for (std::size_t i = 0; i <= presets.size(); ++i) {
        WorkBudget work(credits);
        const bool refused = i == presets.size();
        NavigationProfileBuilder builder(
            *captured.input, {2, i + 1}, {3, i + 1}, composeLimits, work, memory);
        builder.preset(refused ? NavigationPreset{np::LowMemory{2 << 20, 2 << 20, 1 << 19, 0}}
                               : presets[i]);
        auto result = builder.build(limits, work, memory);
        require(bool(result.profile), "profile resolves against shared capture");
        const auto& configuration = result.profile->configuration;
        const auto& values = configuration.values();
        require(values.following->selection.adaptive
                    && values.following->selection.adaptive->lookAheadTime == .6
                    && values.search.maximumStates == common.search.maximumStates
                    && values.execution.maximumStep == common.execution.maximumStep
                    && values.execution.maximumSamplingBytes
                           == common.execution.maximumSamplingBytes,
                "preset preserves observability and physical resources");
        require((configuration.origins().execution == ConfigurationOrigin::profile) == (i == 2)
                    && (configuration.origins().smoothing == ConfigurationOrigin::profile)
                           == (i == 1 || i == 3)
                    && (configuration.origins().path == ConfigurationOrigin::profile) == (i >= 5),
                "preset section provenance");
        auto planned = NavigationBuilder()
                           .body({1}, scene.host)
                           .configuration(configuration)
                           .search(search)
                           .movements(scene.choices)
                           .ground(*scene.mesh, scene.host, {.75, 1}, {1000, 1 << 22})
                           .build({{1, 0, 0}, {}, MovementSupport{1}, 0},
                                  {{2.5, 0, 0}, {}, MovementSupport{1}, 0},
                                  {20, i + 1},
                                  work,
                                  memory);
        require(bool(planned.plan), "ground preset plan");
        for (unsigned j = 0; j < 10000 && planned.plan->report().phase == NavigationPhase::planning;
             ++j)
            planned.plan->advance(64);
        const auto report = planned.plan->report();
        const auto* prepared = planned.plan->prepared();
        if (refused) {
            require(!prepared && report.phase == NavigationPhase::failed
                        && report.problem.issue == NavigationIssue::memoryLimit,
                    "zero path capacity refuses without fallback");
            continue;
        }
        require(prepared && prepared->phases().size() == 1, "direct prepared transition");
        const auto duration = prepared->phases().front().candidate.request().duration;
        std::printf("mode=%zu duration=%.1f cost=%.3f work=%llu searchPeak=%zu retained=%zu\n",
                    i,
                    duration,
                    report.search.cost,
                    static_cast<unsigned long long>(report.search.statistics.work),
                    report.search.statistics.peakBytes,
                    report.sequence.residentBytes);
        require(duration == (i == 4 ? 1.0 : 1.5),
                "duration objective selects faster legal transition");
    }
}

NavigationProfileBuild explicitProfile(const NavigationSettings& common,
                                       unsigned mode,
                                       WorkBudget& work,
                                       TrackingResource& memory) {
    NavigationOverrides changes;
    switch (mode) {
        case 1:
            changes.smoothing = common.smoothing;
            changes.smoothing->maximumAttempts = 0;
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
            changes.routePreference = MovementRoutePreference{MovementRouteMode::fastest};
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
    return builder.build(limits, work, memory);
}
struct PresetRun {
    std::array<Vec3, 128> velocities{};
    std::array<MovementCommandKind, 128> kinds{};
    std::size_t count{}, attempts{};
    double variation{};
    std::uint64_t planning{}, smoothing{}, admission{}, execution{}, physics{};
    bool operator==(const PresetRun&) const = default;
};

enum class PresetRoute {
    direct,
    crossing,
    shortcut
};
PresetRun presetTrip(GroundScene& scene,
                     const NavigationConfiguration& config,
                     PresetRoute route,
                     bool trace,
                     bool framed) {
    const bool crossing = route == PresetRoute::crossing;
    using namespace rgn::studio::simulation;
    TrackingResource memory;
    WorkBudget work(credits), physics(credits);
    WorkContext context{physics, memory};
    SearchRegistry search;
    SmoothingRegistry smoothing;
    auto steering = std::make_shared<SteeringRegistry>();
    const MovementState initial{
        {route == PresetRoute::shortcut ? .6 : 1, 0, 0}, {}, MovementSupport{1}, 0};
    const MovementState goal{{crossing ? 7.0 : (route == PresetRoute::shortcut ? 3.4 : 2.5), 0, 0},
                             {},
                             MovementSupport{crossing ? 2u : 1u},
                             0};
    ForceHost host(scene.host,
                   scene.host,
                   {1},
                   initial,
                   {2, 1000, 20, 20, 1e-7, 1e-7, 1e-7, 1 << 16, ForceConstraint::support, 1e-7});
    PresetRun result;
    const auto start = std::chrono::steady_clock::now();
    auto elapsed = [&] {
        return static_cast<long long>(std::chrono::duration_cast<std::chrono::nanoseconds>(
                                          std::chrono::steady_clock::now() - start)
                                          .count());
    };
    auto built = NavigationBuilder()
                     .body({1}, scene.host)
                     .configuration(config)
                     .search(search)
                     .movements(scene.choices)
                     .ground(*scene.mesh, scene.host, {.75, 1}, {1000, 1 << 22})
                     .build(initial, goal, {20, 1}, work, memory);
    require(bool(built.plan), "preset trial");
    auto& plan = *built.plan;
    for (unsigned i = 0; i < 10000 && plan.report().phase == NavigationPhase::planning; ++i) {
        if (!framed) {
            plan.advance(64);
            continue;
        }
        const auto before = work.used();
        const auto frame = plan.advanceFrame({64, std::chrono::milliseconds(2)});
        require(frame.steps <= 64 && frame.workLimit == credits && frame.workUsed == work.used()
                    && frame.workUsed - before
                           == frame.preparation.credits + frame.validation.credits
                    && !frame.repair.credits
                    && frame.elapsed == frame.preparation.elapsed + frame.validation.elapsed,
                "frame grant, time and stage totals");
        require((frame.stop == NavigationFrameStop::settled)
                        == (plan.report().phase != NavigationPhase::planning)
                    && (!frame.validationPending || !plan.prepared()),
                "only validated routes publish");
    }
    require(plan.prepared(), "prepared preset trial");
    result.planning = work.used();
    const auto ready = elapsed();
    std::array<std::shared_ptr<const MovementModel>, 3> models;
    for (std::size_t i = 0; i < models.size(); ++i)
        models[i] = scene.choices[i].model;
    const auto phases = plan.prepared()->phases();
    const std::array<std::size_t, 1> first{1};
    const auto fixed = std::span(first).first(crossing && phases.size() > 1 ? 1 : 0);
    const auto junction = phases.front().candidate.request().terminal;
    const auto smoothed = plan.smooth(
        smoothing, {{21, 1}, models, fixed, plan.prepared()->revision(), true}, {22, 1}, work);
    require(smoothed.accepted(), "preset smoothing");
    result.attempts = smoothed.report.statistics.attempts;
    require(result.attempts <= config.values().smoothing->maximumAttempts, "preset attempt cap");
    require(fixed.empty()
                || (plan.prepared()->phases().size() > 1
                    && plan.prepared()->phases().front().candidate.request().terminal == junction),
            "protected first phase");
    result.smoothing = work.used() - result.planning;
    const auto smoothedAt = elapsed();
    std::optional<MovementExecution> execution;
    NavigationFollowingInput following{
        steering, {{70, 1}, plan.prepared()->revision(), models, fixed}, {71, 1}};
    const auto admitted = plan.follow(execution, {72, 1}, following, work);
    require(admitted.committed && execution, "preset following admission");
    result.admission = work.used() - result.planning - result.smoothing;
    const auto admittedAt = elapsed();
    long long command{}, movement{};
    while (execution->report().phase != ExecutionPhase::completed
           && result.count < result.velocities.size()) {
        const auto p = execution->propose(host.observe({1}, context), .125);
        require(bool(p.command), "preset command");
        if (!command)
            command = elapsed();
        const auto receipt = host.submit(*p.command, context);
        require(receipt.status == ExecutionReceiptStatus::applied, "preset receipt");
        execution->acknowledge(receipt);
        const auto state = host.snapshot().state;
        if (!movement && state.position != initial.position)
            movement = elapsed();
        const auto previous = result.count ? result.velocities[result.count - 1] : Vec3{};
        result.variation += (state.velocity - previous).length();
        result.velocities[result.count] = state.velocity;
        result.kinds[result.count++] = p.command->kind();
    }
    require(movement && execution->report().phase == ExecutionPhase::completed
                && !host.snapshot().owner
                && (host.snapshot().state.position - goal.position).length()
                       <= config.values().execution.positionTolerance,
            "preset observed arrival and release");
    result.execution = work.used() - result.planning - result.smoothing - result.admission;
    result.physics = physics.used();
    if (trace)
        std::printf(
            "%d %lld %lld %lld %lld %lld %lld %zu %zu %zu %zu %zu %.7f %llu %llu %llu %llu %llu\n",
            int(route),
            ready,
            smoothedAt - ready,
            admittedAt - smoothedAt,
            command,
            movement,
            elapsed(),
            memory.allocations,
            memory.peak,
            memory.live,
            result.count,
            result.attempts,
            result.variation,
            static_cast<unsigned long long>(result.planning),
            static_cast<unsigned long long>(result.smoothing),
            static_cast<unsigned long long>(result.admission),
            static_cast<unsigned long long>(result.execution),
            static_cast<unsigned long long>(result.physics));
    return result;
}
}
using namespace profiles;
void presetTrials(std::size_t rounds, bool trace, bool framed) {
    GroundScene scene;
    scene.walkTimes[0] = 1.5;
    TrackingResource memory;
    WorkBudget work(credits);
    const auto common = presetDefaults();
    for (std::size_t mode = 0; mode < presets.size(); ++mode) {
        auto a = explicitProfile(common, mode, work, memory);
        auto b = resolvePreset(common, presets[mode], work, memory);
        require(a.profile && b.profile, "explicit and preset profiles");
        const auto& expected = a.profile->configuration.values();
        const auto& actual = b.profile->configuration.values();
        require(expected.execution.positionTolerance == actual.execution.positionTolerance
                    && expected.execution.velocityTolerance == actual.execution.velocityTolerance
                    && expected.execution.timeTolerance == actual.execution.timeTolerance
                    && expected.search.maximumBytes == actual.search.maximumBytes
                    && expected.sequence.maximumScratchBytes == actual.sequence.maximumScratchBytes
                    && expected.sequence.maximumRetainedBytes
                           == actual.sequence.maximumRetainedBytes
                    && expected.maximumPathBytes == actual.maximumPathBytes
                    && expected.smoothing->strategy == actual.smoothing->strategy
                    && expected.smoothing->maximumAttempts == actual.smoothing->maximumAttempts
                    && expected.routePreference.has_value() == actual.routePreference.has_value(),
                "explicit and preset settings match");
        for (auto route : {PresetRoute::direct, PresetRoute::crossing, PresetRoute::shortcut}) {
            for (std::size_t r = 0; r < rounds; ++r) {
                const auto& left = a.profile->configuration;
                const auto& right = b.profile->configuration;
                const auto first = presetTrip(scene, r % 2 ? right : left, route, trace, framed);
                const auto second =
                    presetTrip(scene, r % 2 ? left : right, route, trace, framed || !trace);
                if (route == PresetRoute::shortcut && mode < 2)
                    require(first.attempts == (mode == 0 ? 1u : 0u),
                            "responsive cap prevents the shortcut trial");
                require(first == second,
                        "explicit and preset commands, observed velocities and credits match");
            }
        }
    }
}
void profilePresets(std::size_t rounds, bool compact) {
    auto common = presetDefaults();
    const auto start = std::chrono::steady_clock::now();
    std::size_t peak{}, live{}, allocations{}, checksum{};
    std::uint64_t used{};
    for (std::size_t i = 0; i < rounds; ++i) {
        for (unsigned mode = 0; mode < presets.size(); ++mode) {
            TrackingResource memory;
            WorkBudget work(credits);
            {
                auto result = compact ? resolvePreset(common, presets[mode], work, memory)
                                      : explicitProfile(common, mode, work, memory);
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
                rounds * presets.size(),
                static_cast<long long>(elapsed),
                peak,
                live,
                allocations,
                static_cast<unsigned long long>(used),
                checksum);
}

void profilePresetChecks(std::string_view category) {
    if (category == "contracts")
        presetContracts();
    else if (category == "ground")
        presetGround();
    else if (category == "execution")
        presetTrials(1, false, false);
    else
        require(false, "unknown preset category");
}
}
