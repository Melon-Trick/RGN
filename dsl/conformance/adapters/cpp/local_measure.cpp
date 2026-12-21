// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "local.h"
#include "mixed_pilot.h"
#include <charconv>

namespace {
using namespace rgn_tests::mixed_pilot;
using rgn_tests::journey::Clock;
using rgn_tests::journey::limits;

void sample(const Fixture& map,
            const NavigationProfile& profile,
            const NavigationContext& world,
            bool facade) {
    auto pilot = std::make_shared<Pilot>(map, Route{Entry::platform, Exit::verified, 1});
    rgn_tests::TrackingResource memory;
    WorkBudget budget(credits), physical(credits);
    WorkContext logic{budget, memory}, actuation{physical, memory};
    const auto start = Clock::now();
    auto drive = [&](const RobotJourney& view, auto tick) {
        auto first = start, motion = start;
        for (int i = 0; i < 256 && !view.finished(); ++i) {
            const auto update = tick(MissionTime{i});
            require(update.status == DecisionStatus::ready && !update.command, "delivery failed");
            if (first == start && !pilot->effects.empty())
                first = Clock::now();
            if (motion == start && pilot->observed.time > 0)
                motion = Clock::now();
        }
        const auto end = Clock::now();
        const auto status = view.navigation();
        require(view.finished() && status && status->planning && motion != start
                    && !view.pendingMovement(),
                "missing terminal evidence");
        const auto& plan = *status->planning;
        pilot->verify(view, plan, Delivery::target, pilot->effects.size());
        const auto checks = pilot->checks();
        rgn_tests::reportJourney(1,
                                 Delivery::target,
                                 start,
                                 first,
                                 motion,
                                 end,
                                 memory,
                                 plan,
                                 checks.live + checks.planning,
                                 pilot->effects.size(),
                                 0);
    };
    if (facade) {
        dsl::LocalHost host(51, body, profile, world, pilot, *pilot, limits, logic, {});
        auto trip = example::start(host, destination);
        drive(trip.journey(), [&](MissionTime now) {
            return example::onFrame(trip, {now, pilot->observed, step, logic, actuation});
        });
    } else {
        auto opened = RobotBuilder(51, body).usingProfile(profile).in(world).host(pilot).navigateTo(
            destination, limits, logic);
        auto& journey = opened.journey.value();
        drive(journey, [&](MissionTime now) {
            return journey.tick(now, pilot->observed, step, logic, *pilot, actuation);
        });
    }
}
}

int main(int argc, char** argv) try {
    if (argc != 3)
        return 2;
    const std::string_view mode = argv[1], count = argv[2];
    unsigned rounds{};
    const auto parsed = std::from_chars(count.data(), count.data() + count.size(), rounds);
    if ((mode != "direct" && mode != "dsl") || !rounds || parsed.ec != std::errc{}
        || parsed.ptr != count.data() + count.size())
        return 2;
    NativeSetup setup;
    auto profile = setup.profile(false, NavigationRoutingDomains::groundAndVolume);
    setup.ports.resize(4);
    setup.transfers.resize(4);
    WorkBudget work(credits);
    auto captured = setup.contextBuilder(profile)
                        .composition(setup.input())
                        .capture({32, 32, 32, bytes}, work, setup.memory);
    for (unsigned index = 0; index < rounds; ++index)
        sample(*setup.scene, profile, captured.context.value(), mode == "dsl");
} catch (const std::exception& failure) {
    std::fprintf(stderr, "%s\n", failure.what());
    return 1;
}
