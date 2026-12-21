// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "support/mixed_scene.h"
#include "support/source_journey.h"
#include <array>

namespace {
using namespace rgn_tests::mixed;
using rgn_tests::Delivery;
constexpr std::int64_t destination = 2;
constexpr std::size_t bytes = 1 << 20;
enum class Entry {
    platform,
    airborne
};
enum class Exit {
    verified,
    endpoints,
    disconnected
};
struct Route {
    Entry entry;
    Exit exit;
    unsigned id;
};
struct Effect {
    MovementCommandKind kind;
    SourceRevision execution, model;
    std::uint64_t sequence, version;
    MovementState state;
    double time;
    std::optional<SourceRevision> owner;
    friend bool operator==(const Effect&, const Effect&) = default;
};

struct Pilot final : RobotHost, MovementCommandTarget {
    std::shared_ptr<Host> live = std::make_shared<Host>(Vec3{}, false),
                          planning = std::make_shared<Host>(Vec3{}, false);
    MovementObservation observed;
    MovementState goal;
    NavigationSourceDomain initial;
    std::vector<Effect> effects;
    Exit exit;
    Pilot(const Fixture& map, Route route)
        : observed{body,
                   live->revision(),
                   1,
                   0,
                   route.entry == Entry::platform ? map.floor.front() : map.airStart,
                   {}},
          goal(map.floor.back()), initial(observed.state.support ? NavigationSourceDomain::ground
                                                                 : NavigationSourceDomain::volume),
          exit(route.exit) {
        if (route.exit == Exit::endpoints)
            live->landingCoverage = planning->landingCoverage = MovementCoverage::endpoints;
    }
    ConditionReading read(PredicateId, const MissionObservationView&, WorkContext&) override {
        throw std::runtime_error("unexpected condition");
    }
    RobotNavigationInput resolveNavigation(const MissionActionOrder& order,
                                           MovementBody requested,
                                           WorkContext& work) override {
        require(order.input == MissionValue{destination} && requested.value == body.value
                    && work.work.consume(1),
                "mixed intent");
        return {DecisionStatus::ready,
                RobotNavigationRequest{live,
                                       planning,
                                       observed,
                                       {observed.state, initial},
                                       {goal, NavigationSourceDomain::ground},
                                       {{22, 1}, {40, 1}, {41, 1}},
                                       800,
                                       {}}};
    }
    MovementObservation observe(MovementBody requested, WorkContext&) override {
        require(requested.value == body.value, "observe designated body");
        return observed;
    }
    ExecutionReceipt submit(const MovementCommand& command, WorkContext& work) override {
        require(work.work.consume(1) && command.execution().identity == 800
                    && command.sequence() == effects.size() + 1
                    && command.before().state == observed.state
                    && command.before().version == observed.version
                    && command.before().owner == observed.owner
                    && command.end() - command.begin() <= step,
                "mixed dispatch");
        if (command.kind() == MovementCommandKind::advance) {
            require(observed.owner == command.execution(), "advance owner");
            integrateAdvance(*live, command, observed);
        } else {
            require((command.kind() == MovementCommandKind::begin && !observed.owner)
                        || (command.kind() == MovementCommandKind::transition
                            && observed.owner == command.execution()),
                    "phase handoff");
            observed.owner = command.execution();
        }
        ++observed.version;
        auto p = observed.state.position;
        require(p.y >= half && (p.x < 6 - half || p.x > 10 + half || p.y > 2 + half),
                "observed clearance");
        effects.push_back({command.kind(),
                           command.execution(),
                           command.candidate().modelRevision(),
                           command.sequence(),
                           observed.version,
                           observed.state,
                           observed.time,
                           observed.owner});
        return {
            command.execution(), command.sequence(), ExecutionReceiptStatus::applied, {}, observed};
    }
    ExecutionReceipt reconcile(SourceRevision, std::uint64_t, WorkContext&) override {
        throw std::runtime_error("unexpected reconciliation");
    }
    rgn_tests::journey::Checks checks() const {
        return {live->landingChecks, planning->landingChecks};
    }
    void verify(RobotJourney& journey,
                const NavigationSessionReport& plan,
                Delivery delivery,
                std::size_t receipts) const {
        const auto expected = initial == NavigationSourceDomain::ground ? 69u : 43u;
        require(receipts == (exit == Exit::verified ? expected : 0u),
                "mixed dispatch and replay length");
        const auto counts = checks();
        const auto total = counts.live + counts.planning;
        if (exit == Exit::verified) {
            require(journey.arrival() && journey.arrival()->state == goal && total > 0,
                    "observed supported arrival");
            if (delivery != Delivery::offline) {
                require(!observed.owner && effects.size() == expected, "mixed sequence length");
                bool air = false, landed = false;
                for (const auto& e : effects) {
                    if (e.model == airModel && !e.state.support)
                        air = true;
                    if (air && e.model == linkModel && e.state.support == right)
                        landed = true;
                }
                require(landed, "confirmed descent before final walk");
            }
        } else {
            require(plan.phase
                        == (exit == Exit::disconnected ? NavigationSessionPhase::noPath
                                                       : NavigationSessionPhase::failed),
                    "disconnected graph and incomplete coverage have distinct outcomes");
            require(journey.phase() == RobotJourneyPhase::failed && !journey.arrival()
                        && effects.empty() && observed.version == 1 && !observed.owner
                        && (total > 0) == (exit == Exit::endpoints),
                    "refuse unsafe exit before effect");
        }
    }
};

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
