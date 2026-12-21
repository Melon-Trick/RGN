// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "journey_delivery.h"
#include "tracking_resource.h"
#include <rgn/navigation/navigation.h>
#include <string>
#include <vector>

namespace rgn_tests::journey {
using namespace rgn;
using Clock = std::chrono::steady_clock;
constexpr std::size_t bytes = 1 << 20, credits = 1000000;
constexpr RobotJourneyLimits limits{
    {{2, bytes, bytes, 0, 0}, 16 * bytes, 2, bytes, credits, credits, 64}, bytes, bytes, bytes};
inline void require(bool ok, const char* why) {
    if (!ok)
        throw std::runtime_error(why);
}

template <class Effect>
struct Result {
    std::vector<Effect> effects;
    std::uint64_t work;
    unsigned checks;
    NavigationIssue issue;
};
template <class Pilot>
auto drive(const auto& route,
           const RobotTraceScenario& scene,
           double step,

           const NavigationContext& navigation,
           const NavigationProfile& profile,
           Delivery delivery,
           std::span<std::byte> storage,
           std::size_t& length,
           bool measure) {
    rgn_tests::TrackingResource memory;
    WorkBudget budget(credits), physical(credits);
    WorkContext logic{budget, memory}, actuation{physical, memory};
    auto pilot = std::make_shared<Pilot>(route);
    auto start = Clock::now(), first = start, motion = start;
    auto opened = RobotBuilder(51, scene.body)
                      .usingProfile(profile)
                      .in(navigation)
                      .host(pilot)
                      .navigateTo(std::int64_t(2), limits, logic);
    require(opened.journey.has_value(), "open journey");
    auto& journey = *opened.journey;
    auto receipts = rgn_tests::deliverJourney(journey,
                                              pilot,
                                              delivery,
                                              logic,
                                              actuation,
                                              scene,
                                              step,
                                              storage,
                                              length,
                                              start,
                                              first,
                                              motion);
    auto end = Clock::now();
    auto status = journey.navigation();
    require(journey.finished() && !journey.pendingMovement() && status && status->planning,
            "settled journey");
    const auto& plan = *status->planning;
    auto checks = pilot->live->checks + pilot->planning->checks;
    pilot->verify(journey, plan, delivery, receipts);
    if (measure && delivery != Delivery::offline)
        rgn_tests::reportJourney(route.id,
                                 delivery,
                                 start,
                                 first,
                                 motion,
                                 end,
                                 memory,
                                 plan,
                                 checks,
                                 pilot->effects.size(),
                                 length);
    return Result<typename decltype(pilot->effects)::value_type>{
        std::move(pilot->effects), plan.planningWork, checks, journey.problem().issue};
}

template <class Pilot>
void run(const auto& route,
         const RobotTraceScenario& scene,
         double step,
         SearchState goal,
         auto&& makeRoute,
         auto&& emit,
         unsigned rounds,
         std::string_view benchmark) {
    WorkBudget work(credits);
    rgn_tests::TrackingResource memory;
    NavigationSettings settings{std::string(searchAlgorithms::lpaStar),
                                {512, 4096, bytes},
                                {4096, 1e-7, 1e-7},
                                {16, 1 << 18, 1 << 18},
                                {1e-7, 1e-7, 1e-7, step, 4096},
                                1 << 16,
                                NavigationIncrementalResources{1 << 18, 32}};
    auto config = NavigationConfigurationBuilder()
                      .common(settings, {60, 1})
                      .requestPolicy({})
                      .resolve({61, 1}, 256);
    require(config.configuration.has_value(), "resolved settings");
    auto source = makeRoute(work, memory);
    auto capture = NavigationBuilder()
                       .configuration(*config.configuration)
                       .source(source, {0}, goal)
                       .search(std::make_shared<IncrementalSearchRegistry>())
                       .capture({16, 16, 16, bytes}, work, memory);
    require(capture.context.has_value(), "route capture");
    NavigationProfile profile{*config.configuration, *config.configuration};
    std::vector<std::byte> storage(1 << 17);
    for (unsigned i = 0; i < rounds; ++i) {
        std::size_t length{};
        auto trial = [&](Delivery d) {
            return drive<Pilot>(
                route, scene, step, *capture.context, profile, d, storage, length, rounds > 1);
        };
        if (!benchmark.empty()) {
            trial(benchmark == "target"     ? Delivery::target
                  : benchmark == "captured" ? Delivery::captured
                                            : Delivery::recorded);
            continue;
        }
        auto direct = trial(Delivery::target), recorded = trial(Delivery::recorded),
             replay = trial(Delivery::offline);
        const std::vector<std::byte> manual(storage.begin(), storage.begin() + length);
        auto captured = trial(Delivery::captured);
        require(std::ranges::equal(manual, std::span(storage).first(length)), "same capture bytes");
        require(direct.effects == recorded.effects && captured.effects == recorded.effects,
                "same inputs and observations");
        for (auto* r : {&direct, &replay, &captured})
            require(r->work == recorded.work && r->checks == recorded.checks
                        && r->issue == recorded.issue,
                    "same work and validation");
        if (rounds == 1)
            for (auto& effect : recorded.effects)
                emit(route.id, effect);
    }
}
inline int exercise(int argc, char** argv, std::string_view name, unsigned count, auto&& run) {
    try {
        if (argc < 2 || std::string_view(argv[1]) != name)
            return 2;
        const unsigned rounds = argc >= 3 ? std::stoul(argv[2]) : 1;
        const std::string_view benchmark = argc == 4 ? argv[3] : "";
        if (!rounds || argc > 4
            || (argc == 4
                && (rounds < 2
                    || (benchmark != "target" && benchmark != "recorded"
                        && benchmark != "captured"))))
            return 2;
        for (unsigned id = 1; id <= count; ++id)
            run(id, rounds, benchmark);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "%s\n", e.what());
        return 1;
    }
    return 0;
}
}
