// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "local.h"
#include "receipt_target.h"
#include <type_traits>

namespace {
using namespace rgn_tests::mixed_pilot;
using receipt_test::Fault;
using receipt_test::ReceiptTarget;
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
    stationary,
    thread,
    reentrant,
    dropped
};

std::optional<ExecutionReceipt> test(Route route,
                                     Probe probe = Probe::normal,
                                     Fault fault = Fault::none,
                                     std::optional<ExecutionReceipt> previous = {}) {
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
    if (previous)
        reference->executionIdentity = pilot->executionIdentity = previous->execution.identity + 1;
    const auto owner = previous ? 52u : 51u;
    ReceiptTarget directTarget(*reference, fault, previous), target(*pilot, fault, previous);
    auto opened = RobotBuilder(owner, body)
                      .usingProfile(profile)
                      .in(*captured.context)
                      .host(reference)
                      .navigateTo(destination, limits, direct.logic);
    require(opened.journey.has_value(), "direct open");
    auto& baseline = *opened.journey;
    dsl::LocalHost host(
        owner, body, profile, *captured.context, pilot, target, limits, adapted.logic, {});
    require(!runtime().build() && !host.recover(), "missing host and absent journey");
    auto engine = runtime().host(host).build().value();
    require(!engine.robot({body.value + 1}).build(), "unknown body");
    auto robot = engine.robot(body).build().value();
    auto travel = robot.travelTo(destination);
    std::optional<dsl::Trip> trip{example::start(host, destination)};
    require(!travel.start() && !host.recover(), "one active lease");
    bool denied = false;
    auto misuse = [&](dsl::AccessIssue expected) {
        const auto issue = trip->access();
        const auto closing = trip->close();
        trip->cancel();
        const auto attempt =
            trip->tick({{}, pilot->observed, step, adapted.logic, adapted.actuation});
        denied = issue == expected && closing == expected
                 && attempt.status == DecisionStatus::refused && !attempt.command && !host.recover()
                 && !travel.start() && !runtime().host(host).build();
    };
    if (probe == Probe::thread) {
        std::thread foreign([&] { misuse(dsl::AccessIssue::wrongThread); });
        foreign.join();
    } else if (probe == Probe::reentrant) {
        target.duringSubmit = [&] { misuse(dsl::AccessIssue::reentrant); };
    }
    const auto departure = pilot->observed.state;
    if (probe == Probe::interrupt) {
        WorkBudget emptyDirect(0), emptyAdapted(0);
        WorkContext stalledDirect{emptyDirect, direct.memory};
        WorkContext stalledAdapted{emptyAdapted, adapted.memory};
        auto expected = baseline.tick(
            {}, reference->observed, step, stalledDirect, directTarget, direct.actuation);
        auto actual = trip->tick({{}, pilot->observed, step, stalledAdapted, adapted.actuation});
        require(expected.status == DecisionStatus::workLimit && actual.status == expected.status
                    && actual.phase == RobotJourneyPhase::planning && !trip->journey().finished()
                    && !actual.command && !trip->journey().pendingMovement()
                    && pilot->effects.empty() && adapted.physical.used() == 0,
                "T05 exhausted frame must preserve the open journey without dispatch");
    }
    bool recovered = false;
    for (int i = 0; i < 256 && !baseline.finished(); ++i) {
        auto expected = baseline.tick(MissionTime{i},
                                      reference->observed,
                                      step,
                                      direct.logic,
                                      directTarget,
                                      direct.actuation);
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
        require(target.pending == directTarget.pending
                    && target.reconciliations == directTarget.reconciliations,
                "same receipt state");
        if (target.pending) {
            target.verifyPending(actual, trip->journey());
            if (fault == Fault::takeover) {
                baseline.cancel();
                trip->cancel();
            }
        }
        if ((probe == Probe::recover || probe == Probe::dropped) && !recovered
            && pilot->observed.owner) {
            if (probe == Probe::dropped) {
                std::thread foreign(
                    [lease = std::move(*trip)]() mutable { auto releaseHere = std::move(lease); });
                foreign.join();
            }
            trip.reset();
            require(!travel.start() && pilot->observed.owner.has_value(),
                    "no implicit stop or restart");
            trip.emplace(host.recover().value());
            recovered = true;
        }
    }
    const auto& journey = trip->journey();
    const auto status = journey.navigation();
    require((probe == Probe::thread || probe == Probe::reentrant) == denied,
            "T29 typed refusal without consuming the journey");
    require((probe == Probe::recover || probe == Probe::dropped) == recovered && baseline.finished()
                && journey.finished() && !journey.pendingMovement() && status && status->planning,
            "settled");
    require(!target.pending && target.reconciliations == (fault == Fault::none ? 0u : 1u),
            "exactly one reconciliation per fault");
    if (fault == Fault::takeover)
        require(journey.phase() == RobotJourneyPhase::cancelled && !journey.arrival()
                    && journey.stopped() && pilot->effects.size() == 3
                    && pilot->effects.back().kind == MovementCommandKind::interrupt
                    && !pilot->observed.owner && pilot->observed.state.velocity == Vec3{},
                "takeover requires observed braking and release");
    else if (probe == Probe::stationary)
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
    if (fault != Fault::none)
        for (const auto& effect : pilot->effects)
            emit(static_cast<unsigned>(fault), effect);
    return target.advance;
}
}

int main(int argc, char** argv) try {
    if (argc != 2)
        return 2;
    const std::string_view scenario = argv[1];
    constexpr Route platform{Entry::platform, Exit::verified, 1};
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
    else if (scenario == "lost")
        test(platform, Probe::normal, Fault::lost);
    else if (scenario == "duplicate")
        test(platform, Probe::normal, Fault::duplicate);
    else if (scenario == "late")
        test(platform, Probe::normal, Fault::late, test(platform).value());
    else if (scenario == "takeover")
        test(platform, Probe::normal, Fault::takeover);
    else if (scenario == "callback")
        test(platform, Probe::normal, Fault::callback);
    else if (scenario == "thread")
        test(platform, Probe::thread);
    else if (scenario == "reentrant")
        test(platform, Probe::reentrant);
    else if (scenario == "dropped")
        test(platform, Probe::dropped);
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
