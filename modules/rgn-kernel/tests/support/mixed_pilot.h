// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "mixed_scene.h"
#include "source_journey.h"
#include <array>

namespace rgn_tests::mixed_pilot {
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
    std::uint64_t executionIdentity{800};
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
                                       executionIdentity,
                                       {}}};
    }
    MovementObservation observe(MovementBody requested, WorkContext&) override {
        require(requested.value == body.value, "observe designated body");
        return observed;
    }
    ExecutionReceipt submit(const MovementCommand& command, WorkContext& work) override {
        require(work.work.consume(1) && command.execution().identity == executionIdentity
                    && command.sequence() == effects.size() + 1
                    && command.before().state == observed.state
                    && command.before().version == observed.version
                    && command.before().owner == observed.owner
                    && command.end() - command.begin() <= step,
                "mixed dispatch");
        if (command.kind() == MovementCommandKind::advance) {
            require(observed.owner == command.execution(), "advance owner");
            integrateAdvance(*live, command, observed);
        } else if (command.kind() == MovementCommandKind::interrupt) {
            require(observed.owner == command.execution(), "braking owner");
            // Same constant deceleration as the Java fixture. Integrate the
            // measured velocity until rest before releasing the driver.
            constexpr double deceleration = 6;
            const auto v = observed.state.velocity;
            const auto duration = std::hypot(v.x, v.y, v.z) / deceleration;
            observed.state.position = observed.state.position + v * (duration / 2);
            observed.state.velocity = {};
            observed.time += duration;
            observed.owner.reset();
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
    void verify(const RobotJourney& journey,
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

inline void emit(unsigned id, const Effect& effect) {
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
}
