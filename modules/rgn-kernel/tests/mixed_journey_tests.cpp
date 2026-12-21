// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "support/mixed_pilot.h"

namespace {
using namespace rgn_tests::mixed_pilot;

void emit(unsigned id, const Effect& effect) {
    auto p = effect.state.position, v = effect.state.velocity;
    auto scale = [](double x) { return std::llround(x * 1e6); };
    std::printf(
        "rgn-mixed %u %llu %d %lld %lld %lld %lld %lld %lld %lld %llu %llu %d\n",
        id,
        static_cast<unsigned long long>(effect.sequence),
        int(effect.kind),
        scale(effect.time),
        scale(p.x),
        scale(p.y),
        scale(p.z),
        scale(v.x),
        scale(v.y),
        scale(v.z),
        static_cast<unsigned long long>(effect.state.support.value_or(MovementSupport{}).value),
        static_cast<unsigned long long>(effect.model.revision),
        int(!effect.owner));
}
void run(Route route, unsigned rounds, std::string_view benchmark) {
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
    require(captured.context.has_value(), "capture mixed scene");
    constexpr std::string_view config =
        "A* LPA* step .125 surface 3/1 space 12/2 transfer 0/2,4 v24 a64 control72";
    const std::string geometry =
        "two platforms x0..6 10..16 y0 z0..8 gravity -8 barrier x6..10 y0..2 half .25 ports x4,12 y4 z4 variant "
        + std::to_string(route.id);
    const RobotTraceScenario scene{{6, 1},
                                   {73, 1},
                                   Host::initialRevision,
                                   body,
                                   1,
                                   1,
                                   std::as_bytes(std::span(config)),
                                   std::as_bytes(std::span(geometry))};
    rgn_tests::journey::compareDelivery(
        route.id,
        scene,
        step,
        *captured.context,
        profile,
        [&] { return std::make_shared<Pilot>(*setup.scene, route); },
        emit,
        1 << 18,
        rounds,
        benchmark);
}
}

int main(int argc, char** argv) {
    constexpr std::array entries{Entry::platform, Entry::airborne};
    constexpr std::array exits{Exit::verified, Exit::endpoints, Exit::disconnected};
    return rgn_tests::journey::exercise(
        argc,
        argv,
        "robot-mixed",
        entries.size() * exits.size(),
        [&](unsigned id, unsigned rounds, std::string_view mode) {
            run({entries[(id - 1) % entries.size()], exits[(id - 1) / entries.size()], id},
                rounds,
                mode);
        });
}
