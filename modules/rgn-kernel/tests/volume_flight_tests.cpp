// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "support/robot_trace.h"
#include "support/box_world.h"
#include "support/volume_scene.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace rgn_tests {
using namespace rgn;
namespace {
using namespace rgn::studio::simulation;
constexpr MissionValue destination{std::int64_t{17}};
enum class Expected {
    arrival,
    collision,
    acceleration
};
void check(bool valid, const char* why) {
    if (!valid)
        throw std::runtime_error(why);
}

struct Flight {
    const NavigationProfile& profile;
    SourceRevision profileRevision, world;
    MovementBody body;
    double half, lane, force, seconds;
    Expected expected;
    std::span<const Aabb> solids;
    std::string_view model;
    MovementState start() const {
        return {{.5, 1, lane}, {}, {}, 0};
    }
    MovementState goal() const {
        return {{7, 5.5, lane}, {}, {}, 0};
    }
    std::uint64_t owner() const {
        return 799 + body.value;
    }
    std::shared_ptr<BoxWorld> airspace() const {
        auto value = std::make_shared<BoxWorld>();
        value->field = {};
        value->body = body;
        value->version = world;
        value->shape = BodyBoxes({.2, half, .2});
        value->sceneObstacles = solids;
        return value;
    }
    RobotTraceScenario scene() const {
        const std::string_view geometry =
            solids.size() == 1
                ? "cube 0 8 depth 2 roof 2.5 5.2 2.1 start .5 1 end 7 5.5 zero-gravity"
            : lane == 1
                ? "cube 0 8 depth 2 roof 2.5 5.2 2.1 panels 1.35 1.55 divider 3.9 4.1 start .5 1 1 end 7 5.5 1 zero-gravity"
                : "cube 0 8 depth 2 roof 2.5 5.2 2.1 panels 1.35 1.55 divider 3.9 4.1 start .5 1 7 end 7 5.5 7 zero-gravity";
        return {{4, 1},
                profileRevision,
                world,
                body,
                1,
                1,
                std::as_bytes(std::span(model)),
                std::as_bytes(std::span(geometry))};
    }
};

struct Pilot final : RobotHost {
    const Flight& flight;
    std::shared_ptr<BoxWorld> live, planning;
    ForceHost target;
    unsigned collisions{};
    std::optional<MovementObservation> recorded;
    bool waiting{};

    Pilot(const FlightSetup& setup, const Flight& f)
        : flight(f), live(f.airspace()), planning(f.airspace()),
          target(*live, setup.contacts, f.body, f.start(), [&] {
              auto s = setup.actuator;
              s.maximumForce = f.force;
              return s;
          }()) {
        planning->hook = [this](const MovementCandidate& candidate,
                                MovementTrajectory& path,
                                WorkContext& work) {
            const auto checked = planning->validateBody(candidate, path, work);
            if (checked.refusal == MovementRefusal::collision
                && candidate.request().initial.position.z == 1
                && candidate.request().terminal.position.z == 1
                && candidate.request().initial.position.y == 1
                && candidate.request().terminal.position.y == 1)
                ++collisions;
            return checked;
        };
    }
    ConditionReading read(PredicateId, const MissionObservationView&, WorkContext&) override {
        throw std::runtime_error("unexpected flight condition");
    }
    RobotNavigationInput resolveNavigation(const MissionActionOrder& order,
                                           MovementBody body,
                                           WorkContext& work) override {
        check(order.input == destination && body.value == flight.body.value && work.work.consume(1),
              "route belongs to body");
        const auto observation = recorded ? *recorded : target.observe(body, work);
        return {DecisionStatus::ready,
                RobotNavigationRequest{live,
                                       planning,
                                       observation,
                                       {observation.state, {}},
                                       {flight.goal(), {}},
                                       {{22, 1}, {40, 1}, {41, body.value}},
                                       flight.owner(),
                                       {}}};
    }
};

struct Run {
    WorkBudget budget;
    WorkContext work;
    std::shared_ptr<Pilot> pilot;
    RobotJourney journey;
    std::vector<std::byte> bytes;
    RobotTraceTrial trial;
    FlightTiming timing;

    Run(const FlightSetup& setup, const Flight& flight, bool capture)
        : budget(setup.limits.robot.planningCredits), work{budget, setup.memory},
          pilot(std::make_shared<Pilot>(setup, flight)),
          journey(std::move(RobotBuilder(flight.owner(), flight.body)
                                .usingProfile(flight.profile)
                                .in(setup.navigation)
                                .host(pilot)
                                .navigateTo(destination, setup.limits, work)
                                .journey)
                      .value()),
          bytes(capture ? (flight.seconds > 2 ? 1 << 18 : 1 << 17) : 0), trial{bytes} {
        trial.automatic = !capture;
        if (capture)
            trial.writer.emplace(bytes, flight.scene());
    }
    FlightLeg leg() {
        return {trial, journey, pilot->target, pilot->live->version, pilot->waiting, work, &timing};
    }
    void outcome() const {
        const auto& f = pilot->flight;
        if (f.expected == Expected::arrival) {
            check(journey.phase() == RobotJourneyPhase::arrived && journey.arrival()
                      && journey.arrival()->state == f.goal(),
                  "confirmed flight arrival");
        } else {
            const auto status = journey.navigation();
            check(status && status->planning
                      && status->planning->phase == NavigationSessionPhase::noPath,
                  "refusal is a completed search");
            check(journey.phase() == RobotJourneyPhase::failed && !journey.arrival()
                      && trial.settled.empty() && pilot->target.snapshot().state == f.start()
                      && !pilot->target.appliedCommands,
                  "refusal before any effect");
            check((pilot->collisions > 0) == (f.expected == Expected::collision),
                  "distinct clearance and acceleration failures");
        }
    }
    void replay(const FlightSetup& setup) const {
        check(trial.status == RobotTraceStatus::complete, "complete flight trace");
        RobotReplay source(trial.writer->bytes(), bytes.size());
        const auto& input = source.scenario();
        const auto scene = pilot->flight.scene();
        check(input.schema == scene.schema && input.world == scene.world
                  && input.profile == scene.profile && input.body.value == scene.body.value
                  && input.metresPerUnit == 1 && input.secondsPerTimeUnit == 1
                  && std::ranges::equal(input.configuration, scene.configuration)
                  && std::ranges::equal(input.geometry, scene.geometry),
              "replay the exact flight variant");
        Run offline(setup, pilot->flight, false);
        offline.trial.replay = &source;
        offline.trial.verify(
            offline.journey, offline.work, offline.pilot->waiting, offline.pilot->recorded);
        check(offline.trial.status == RobotTraceStatus::complete
                  && !offline.pilot->target.appliedCommands
                  && offline.trial.acknowledged == trial.settled.size(),
              "isolated flight replay");
        offline.outcome();
    }
    void verify(const FlightSetup& setup, const Run& automatic) const {
        outcome();
        automatic.outcome();
        check(trial.settled == automatic.trial.settled, "equivalent pilots");
        replay(setup);
        const auto& f = pilot->flight;
        if (f.expected != Expected::arrival)
            return;
        bool crossed = false, climbed = false;
        for (const auto& effect : trial.settled) {
            const auto p = effect.state.position;
            check(effect.execution.identity == f.owner() && effect.world == f.world
                      && effect.disposition == ExecutionReceiptStatus::applied && p.z == f.lane
                      && p.x >= .2 && p.y >= f.half && p.x <= 7.8 && p.y <= 8 - f.half,
                  "observed body inside its own corridor");
            if (p.x + .2 >= 2.5 && p.x - .2 <= 5.2) {
                check(p.y + f.half < (f.lane == 1 ? 1.35 : 1.55), "observed clearance");
                crossed = true;
            }
            if (p.y > 1) {
                check(crossed && p.x - .2 > 5.2, "rise beyond the panel");
                climbed = true;
            }
        }
        check(crossed && climbed && trial.settled.back().time == 7 * f.seconds,
              "observed passage and profile duration");
    }
    void report(unsigned scenario) const {
        std::printf("flight-time %u %u %s %lld %lld %zu %zu\n",
                    scenario,
                    static_cast<unsigned>(pilot->flight.body.value),
                    trial.automatic ? "auto" : "recorded",
                    static_cast<long long>(timing.throughFirst.count()),
                    static_cast<long long>(timing.afterFirst.count()),
                    trial.settled.size(),
                    trial.written);
    }
    void emit(const char* family, unsigned scenario) const {
        for (const auto& effect : trial.settled) {
            const auto p = effect.state.position, v = effect.state.velocity;
            auto scaled = [](double x) { return std::llround(x * 1e6); };
            std::printf("%s %u %llu %d %lld %lld %lld %lld %lld %lld %lld %d\n",
                        family,
                        scenario,
                        static_cast<unsigned long long>(effect.sequence),
                        int(effect.kind),
                        scaled(effect.time),
                        scaled(p.x),
                        scaled(p.y),
                        scaled(p.z),
                        scaled(v.x),
                        scaled(v.y),
                        scaled(v.z),
                        int(!effect.owner));
        }
    }
};
}

void droneContracts(const FlightSetup& setup, const NavigationProfile& profile) {
    const std::array panel{box({2.5, 1.35, 0}, {5.2, 8, 8})};
    for (unsigned variant = 1; variant <= 4; ++variant) {
        const Flight drone{
            profile,
            {61, 1},
            {7, variant},
            {1},
            variant / 10.,
            1,
            1000,
            2,
            variant == 4 ? Expected::collision : Expected::arrival,
            panel,
            "drone-v1 lpa* 128 128 8388608 spatial 20 1 100 100 100 10 control 100 "
            "cost 1 0 0 durations 2 3 free mass 2 force 1000 step .125 owner 800 goal 17 "
            "panel 1.35 full-z lane 1 half .2 variant/10 .2"};
        Run automatic(setup, drone, false), manual(setup, drone, true);
        exerciseFlights(automatic.leg(), {}, setup.step, 512);
        exerciseFlights(manual.leg(), {}, setup.step, 512);
        manual.verify(setup, automatic);
        manual.emit("rgn-drone", variant);
    }
}

void sharedFlightContracts(const FlightSetup& setup,
                           const NavigationProfile& light,
                           const NavigationProfile& cargo,
                           const NavigationProfile& limited) {
    const std::array panels{box({2.5, 1.35, 0}, {5.2, 8, 4}),
                            box({2.5, 1.55, 4}, {5.2, 8, 8}),
                            box({0, 0, 3.9}, {8, 8, 4.1})};
    for (unsigned scenario = 1; scenario <= 4; ++scenario) {
        const bool swap = scenario == 2, shortPhase = scenario == 3;
        const Flight a{
            light,
            {61, 2},
            {7, 1},
            {1},
            .2,
            swap ? 7. : 1.,
            16,
            2,
            Expected::arrival,
            panels,
            "light 30 1 spatial cost 1 0 0 step .125 mass 2 LPA* owner 800 goal 17 half .2 .2 .2 acceleration 8 force 16 duration 2"};
        const Flight b{
            shortPhase ? limited : cargo,
            {61, shortPhase ? 4u : 3u},
            {8, 1},
            {2},
            .4,
            swap ? 1. : 7.,
            2,
            shortPhase ? 2. : 4.,
            swap         ? Expected::collision
            : shortPhase ? Expected::acceleration
                         : Expected::arrival,
            panels,
            shortPhase
                ? "limited 32 1 spatial cost 1 0 0 step .125 mass 2 LPA* owner 801 goal 17 half .2 .4 .2 acceleration 1 force 2 duration 2"
                : "cargo 31 1 spatial cost 1 0 0 step .125 mass 2 LPA* owner 801 goal 17 half .2 .4 .2 acceleration 1 force 2 duration 4"};
        Run autoA(setup, a, false), autoB(setup, b, false), manualA(setup, a, true),
            manualB(setup, b, true);
        const auto drive = [&](Run& one, Run& two) {
            if (scenario == 4)
                exerciseFlights(two.leg(), one.leg(), setup.step, 512);
            else
                exerciseFlights(one.leg(), two.leg(), setup.step, 512);
        };
        drive(autoA, autoB);
        drive(manualA, manualB);
        manualA.verify(setup, autoA);
        manualB.verify(setup, autoB);
        for (auto* run : {&autoA, &autoB, &manualA, &manualB})
            run->report(scenario);
        manualA.emit("rgn-shared", 2 * scenario - 1);
        manualB.emit("rgn-shared", 2 * scenario);
    }
}
}
