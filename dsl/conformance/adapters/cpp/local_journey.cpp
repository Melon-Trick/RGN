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

enum class Probe {
    normal,
    recover,
    interrupt,
    stationary
};

void test(Route route, Probe probe = Probe::normal) {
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
    if (probe == Probe::stationary)
        reference->goal = pilot->goal = pilot->observed.state;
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
    const auto departure = pilot->observed.state;
    if (probe == Probe::interrupt) {
        WorkBudget emptyDirect(0), emptyAdapted(0);
        WorkContext stalledDirect{emptyDirect, direct.memory};
        WorkContext stalledAdapted{emptyAdapted, adapted.memory};
        auto expected = baseline.tick(
            {}, reference->observed, step, stalledDirect, *reference, direct.actuation);
        auto actual = trip->tick({{}, pilot->observed, step, stalledAdapted, adapted.actuation});
        require(expected.status == DecisionStatus::workLimit && actual.status == expected.status
                    && actual.phase == RobotJourneyPhase::planning && !trip->journey().finished()
                    && !actual.command && !trip->journey().pendingMovement()
                    && pilot->effects.empty() && adapted.physical.used() == 0,
                "T05 exhausted frame must preserve the open journey without dispatch");
    }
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
        if (probe == Probe::recover && !recovered && pilot->observed.owner) {
            trip.reset();
            require(!travel.start() && pilot->observed.owner.has_value(),
                    "no implicit stop or restart");
            trip.emplace(host.recover().value());
            recovered = true;
        }
    }
    const auto& journey = trip->journey();
    const auto status = journey.navigation();
    require((probe == Probe::recover) == recovered && baseline.finished() && journey.finished()
                && !journey.pendingMovement() && status && status->planning,
            "settled");
    if (probe == Probe::stationary)
        require(journey.phase() == RobotJourneyPhase::arrived && journey.arrival()
                    && journey.arrival()->state == departure && pilot->effects.empty()
                    && adapted.physical.used() == 0,
                "T01 observed arrival without movement");
    else
        pilot->verify(journey, *status->planning, Delivery::target, pilot->effects.size());
    if (route.entry == Entry::airborne && route.exit == Exit::verified) {
        require(departure.velocity == Vec3{0, 1, 0} && !departure.support
                    && pilot->effects.front().kind == MovementCommandKind::begin
                    && pilot->effects.front().state == departure,
                "T02 observed velocity and lack of ground contact survive preparation");
    }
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

int main(int argc, char** argv) try {
    if (argc != 2)
        return 2;
    const std::string_view scenario = argv[1];
    if (scenario == "ground")
        test({Entry::platform, Exit::verified, 1});
    else if (scenario == "ownership")
        test({Entry::platform, Exit::verified, 1}, Probe::recover);
    else if (scenario == "stationary")
        test({Entry::platform, Exit::verified, 1}, Probe::stationary);
    else if (scenario == "airborne")
        test({Entry::airborne, Exit::verified, 2});
    else if (scenario == "budget")
        test({Entry::platform, Exit::verified, 1}, Probe::interrupt);
    else if (scenario == "incomplete")
        test({Entry::platform, Exit::endpoints, 3});
    else if (scenario == "airborne-incomplete")
        test({Entry::airborne, Exit::endpoints, 4});
    else if (scenario == "disconnected")
        test({Entry::platform, Exit::disconnected, 5});
    else if (scenario == "airborne-disconnected")
        test({Entry::airborne, Exit::disconnected, 6});
    else
        return 2;
} catch (const std::exception& failure) {
    std::fprintf(stderr, "%s\n", failure.what());
    return 1;
}
