// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "support/mixed_scene.h"
#include "support/robot_replay.h"
#include <chrono>

namespace {
using namespace rgn_tests::mixed;
using Clock = std::chrono::steady_clock;
constexpr std::int64_t destination = 2;
constexpr std::size_t bytes = 1 << 20;
constexpr RobotJourneyLimits limits{
    {{2, bytes, bytes, 0, 0}, 16 * bytes, 2, bytes, credits, credits, 64}, bytes, bytes, bytes};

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
    Pilot(const Fixture& map, Route route)
        : observed{body,
                   live->revision(),
                   1,
                   0,
                   route.entry == Entry::platform ? map.floor.front() : map.airStart,
                   {}},
          goal(map.floor.back()), initial(observed.state.support ? NavigationSourceDomain::ground
                                                                 : NavigationSourceDomain::volume) {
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
};

enum class Delivery {
    target,
    recorded,
    offline
};
struct Outcome {
    std::vector<Effect> effects;
    std::uint64_t work;
    std::size_t checks;
    NavigationIssue issue;
    void emit(unsigned id) const {
        for (const auto& effect : effects) {
            auto p = effect.state.position, v = effect.state.velocity;
            auto scale = [](double x) { return std::llround(x * 1e6); };
            std::printf("rgn-mixed %u %llu %d %lld %lld %lld %lld %lld %lld %lld %llu %llu %d\n",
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
                        static_cast<unsigned long long>(
                            effect.state.support.value_or(MovementSupport{}).value),
                        static_cast<unsigned long long>(effect.model.revision),
                        int(!effect.owner));
        }
    }
};
Outcome drive(Route route,
              const Fixture& map,
              const NavigationContext& navigation,
              const NavigationProfile& profile,
              Delivery delivery,
              std::span<std::byte> storage,
              std::size_t& length,
              bool measure) {
    rgn_tests::TrackingResource memory;
    WorkBudget budget(credits), physical(credits);
    WorkContext logic{budget, memory}, actuation{physical, memory};
    auto pilot = std::make_shared<Pilot>(map, route);
    auto& observation = pilot->observed;
    constexpr std::string_view config =
        "A* LPA* step .125 surface 3/1 space 12/2 transfer 0/2,4 v24 a64 control72";
    const std::string geometry =
        "two platforms x0..6 10..16 y0 z0..8 gravity -8 barrier x6..10 y0..2 half .25 ports x4,12 y4 z4 variant "
        + std::to_string(route.id);
    const RobotTraceScenario scene{{6, 1},
                                   {73, 1},
                                   pilot->live->revision(),
                                   body,
                                   1,
                                   1,
                                   std::as_bytes(std::span(config)),
                                   std::as_bytes(std::span(geometry))};
    auto start = Clock::now(), first = start, motion = start;
    auto opened = RobotBuilder(51, body)
                      .usingProfile(profile)
                      .in(navigation)
                      .host(pilot)
                      .navigateTo(destination, limits, logic);
    require(opened.journey.has_value(), "open mixed journey");
    auto& journey = *opened.journey;
    if (delivery == Delivery::offline) {
        RobotReplay replay(storage.first(length), storage.size());
        const auto& input = replay.scenario();
        require(input.schema == scene.schema && input.profile == scene.profile
                    && input.world == scene.world && input.body.value == body.value
                    && input.metresPerUnit == 1 && input.secondsPerTimeUnit == 1
                    && std::ranges::equal(input.configuration, scene.configuration)
                    && std::ranges::equal(input.geometry, scene.geometry),
                "replay mixed setup");
        auto summary =
            rgn_tests::verifyJourney(replay, journey, logic, [&](const RobotTraceTick& tick) {
                require(tick.events.empty(), "unexpected terrain event");
                observation = tick.observation;
            });
        require(replay.status() == RobotTraceStatus::complete && pilot->effects.empty()
                    && summary.receipts
                           == (route.exit == Exit::verified
                                   ? (route.entry == Entry::platform ? 69 : 43)
                                   : 0),
                "isolated mixed replay");
    } else {
        std::optional<RobotTraceWriter> writer;
        if (delivery == Delivery::recorded)
            writer.emplace(storage, scene);
        for (int i = 0; i < 256 && !journey.finished(); ++i) {
            RobotTraceTick tick{MissionTime{i}, observation, step, budget.limit() - budget.used()};
            if (writer) {
                auto next = journey.tick(tick.now, observation, step, logic);
                writer->tick(tick, next, journey.problem());
                if (next.command) {
                    auto receipt = pilot->submit(*next.command, actuation);
                    auto available = budget.limit() - budget.used();
                    auto update = journey.receiveMovement(receipt, budget);
                    writer->receipt({receipt, available}, update);
                    require(update.status == DecisionStatus::ready, "confirmed mixed command");
                }
            } else {
                auto next = journey.tick(tick.now, observation, step, logic, *pilot, actuation);
                require(!next.command, "automatic owns dispatch");
            }
            if (first == start && !pilot->effects.empty())
                first = Clock::now();
            if (motion == start && observation.time > 0)
                motion = Clock::now();
        }
        if (writer) {
            require(writer->finish(journey) == RobotTraceStatus::complete, "record mixed journey");
            length = writer->bytes().size();
        }
    }
    auto end = Clock::now();
    const auto status = journey.navigation();
    const auto problem = journey.problem();
    const auto checks = pilot->planning->landingChecks + pilot->live->landingChecks;
    require(journey.finished() && !journey.pendingMovement() && status && status->planning,
            "settled mixed journey");
    const auto& plan = *status->planning;
    if (route.exit == Exit::verified) {
        require(journey.arrival() && journey.arrival()->state == pilot->goal && checks > 0,
                "observed supported arrival");
        if (delivery != Delivery::offline) {
            require(!observation.owner
                        && pilot->effects.size() == (route.entry == Entry::platform ? 69 : 43),
                    "mixed sequence length");
            bool air = false, landed = false;
            for (const auto& e : pilot->effects) {
                if (e.model == airModel && !e.state.support)
                    air = true;
                if (air && e.model == linkModel && e.state.support == right)
                    landed = true;
            }
            require(landed, "confirmed descent before final walk");
        }
    } else {
        require(plan.phase
                    == (route.exit == Exit::disconnected ? NavigationSessionPhase::noPath
                                                         : NavigationSessionPhase::failed),
                "disconnected graph and incomplete coverage have distinct outcomes");
        require(journey.phase() == RobotJourneyPhase::failed && !journey.arrival()
                    && pilot->effects.empty() && observation.version == 1 && !observation.owner
                    && (checks > 0) == (route.exit == Exit::endpoints),
                "refuse unsafe exit before effect");
    }
    if (measure && delivery != Delivery::offline) {
        auto us = [&](auto instant) {
            return std::chrono::duration<double, std::micro>(instant - start).count();
        };
        std::printf("sample %u %u %.3f %.3f %.3f %zu %zu %llu %zu %zu %zu %zu\n",
                    route.id,
                    unsigned(delivery),
                    us(first),
                    us(motion),
                    us(end),
                    memory.allocations,
                    memory.peak,
                    static_cast<unsigned long long>(plan.planningWork),
                    plan.sourceResidentBytes,
                    checks,
                    pilot->effects.size(),
                    delivery == Delivery::recorded ? length : 0);
    }
    return {std::move(pilot->effects), plan.planningWork, checks, problem.issue};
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
    std::vector<std::byte> storage(1 << 18);
    for (unsigned i = 0; i < rounds; ++i) {
        std::size_t length{};
        auto trial = [&](Delivery delivery) {
            return drive(route,
                         *setup.scene,
                         *captured.context,
                         profile,
                         delivery,
                         storage,
                         length,
                         rounds > 1);
        };
        if (!benchmark.empty()) {
            trial(benchmark == "target" ? Delivery::target : Delivery::recorded);
            continue;
        }
        const auto automatic = trial(Delivery::target);
        const auto recorded = trial(Delivery::recorded);
        const auto offline = trial(Delivery::offline);
        require(automatic.effects == recorded.effects, "same mixed effects");
        for (auto result : {&automatic, &offline})
            require(result->work == recorded.work && result->issue == recorded.issue
                        && result->checks == recorded.checks,
                    "same mixed planning and checks");
        if (rounds == 1)
            recorded.emit(route.id);
    }
}
}
int main(int argc, char** argv) {
    try {
        if (argc < 2 || std::string_view(argv[1]) != "robot-mixed")
            return 2;
        const unsigned rounds = argc >= 3 ? std::stoul(argv[2]) : 1;
        const std::string_view benchmark = argc == 4 ? argv[3] : "";
        if (!rounds || argc > 4
            || (argc == 4 && (rounds < 2 || (benchmark != "target" && benchmark != "recorded"))))
            return 2;
        unsigned id = 0;
        for (auto exit : {Exit::verified, Exit::endpoints, Exit::disconnected})
            for (auto entry : {Entry::platform, Entry::airborne})
                run({entry, exit, ++id}, rounds, benchmark);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "%s\n", e.what());
        return 1;
    }
}
