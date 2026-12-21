// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "local.h"
#include "mixed_pilot.h"
#include <type_traits>

namespace {
using namespace rgn_tests::mixed_pilot;
using rgn_tests::journey::limits;
static_assert(!std::is_copy_constructible_v<dsl::Trip>);
static_assert(std::is_nothrow_move_constructible_v<dsl::Trip>);

struct Counters {
    rgn_tests::TrackingResource memory;
    WorkBudget budget{credits}, physical{credits};
    WorkContext logic{budget, memory}, actuation{physical, memory};
};

void test(Route route, bool recover) {
    NativeSetup setup;
    auto profile = setup.profile(false, NavigationRoutingDomains::groundAndVolume);
    setup.ports.resize(4);
    setup.transfers.resize(route.exit == Exit::disconnected ? 2 : 4);
    auto input = setup.input();
    if (route.entry == Entry::airborne)
        input.initialDomain = NavigationSourceDomain::volume;
    WorkBudget work(credits);
    auto captured = setup.contextBuilder(profile).composition(input).capture(
        {32, 32, 32, bytes}, work, setup.memory);
    require(captured.context.has_value(), "capture local context");

    Counters direct, adapted;
    auto reference = std::make_shared<Pilot>(*setup.scene, route);
    auto pilot = std::make_shared<Pilot>(*setup.scene, route);
    auto opened = RobotBuilder(51, body)
                      .usingProfile(profile)
                      .in(*captured.context)
                      .host(reference)
                      .navigateTo(destination, limits, direct.logic);
    require(opened.journey.has_value(), "direct open");
    auto& baseline = *opened.journey;
    dsl::LocalHost host(
        51, body, profile, *captured.context, pilot, *pilot, limits, adapted.logic, {});
    require(!runtime().build() && !host.recover(), "missing host and absent journey");
    auto engine = runtime().host(host).build().value();
    require(!engine.robot({body.value + 1}).build(), "unknown body");
    auto robot = engine.robot(body).build().value();
    auto travel = robot.travelTo(destination);
    std::optional<dsl::Trip> trip{example::start(host, destination)};
    require(!travel.start() && !host.recover(), "one active lease");
    bool recovered = false;
    for (int i = 0; i < 256 && !baseline.finished(); ++i) {
        auto expected = baseline.tick(
            MissionTime{i}, reference->observed, step, direct.logic, *reference, direct.actuation);
        auto actual = example::onFrame(
            *trip, {MissionTime{i}, pilot->observed, step, adapted.logic, adapted.actuation});
        require(actual.status == expected.status && actual.phase == expected.phase
                    && actual.event == expected.event && !actual.command && !expected.command
                    && trip->journey().problem().issue == baseline.problem().issue
                    && trip->journey().failure() == baseline.failure(),
                "same step and first cause");
        require(pilot->effects == reference->effects && pilot->checks() == reference->checks(),
                "same commands, receipts and validation");
        require(direct.budget.used() == adapted.budget.used()
                    && direct.physical.used() == adapted.physical.used()
                    && direct.memory.peak == adapted.memory.peak
                    && direct.memory.allocations == adapted.memory.allocations,
                "same grants and memory");
        if (recover && !recovered && pilot->observed.owner) {
            trip.reset();
            require(!travel.start() && pilot->observed.owner.has_value(),
                    "no implicit stop or restart");
            trip.emplace(host.recover().value());
            recovered = true;
        }
    }
    const auto& journey = trip->journey();
    const auto status = journey.navigation();
    require(recover == recovered && baseline.finished() && journey.finished()
                && !journey.pendingMovement() && status && status->planning,
            "settled");
    pilot->verify(journey, *status->planning, Delivery::target, pilot->effects.size());
    trip.reset();
    require(!travel.start() && !host.recover(), "settled identity");
    std::printf("effects=%zu work=%llu physical=%llu peak=%zu allocations=%zu\n",
                pilot->effects.size(),
                static_cast<unsigned long long>(adapted.budget.used()),
                static_cast<unsigned long long>(adapted.physical.used()),
                adapted.memory.peak,
                adapted.memory.allocations);
}
}

int main(int argc, char** argv) {
    if (argc != 2)
        return 2;
    const std::string_view scenario = argv[1];
    if (scenario == "ground" || scenario == "ownership")
        test({Entry::platform, Exit::verified, 1}, scenario == "ownership");
    else if (scenario == "airborne")
        test({Entry::airborne, Exit::verified, 2}, false);
    else if (scenario == "incomplete")
        test({Entry::platform, Exit::endpoints, 3}, false);
    else if (scenario == "airborne-incomplete")
        test({Entry::airborne, Exit::endpoints, 4}, false);
    else if (scenario == "disconnected")
        test({Entry::platform, Exit::disconnected, 5}, false);
    else if (scenario == "airborne-disconnected")
        test({Entry::airborne, Exit::disconnected, 6}, false);
    else
        return 2;
}
