// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/navigation.h>
#include <rgn/movement/movement_builder.h>
#include "support/tracking_resource.h"
#include "simulation/scene_world.h"
#include "simulation/movement_descriptions.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <stdexcept>

namespace {
using namespace rgn;
using namespace rgn::studio::simulation;
namespace demo = rgn::studio::simulation::demonstration;
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
constexpr std::array strategies{steeringAlgorithms::flee,
                                steeringAlgorithms::matchVelocity,
                                steeringAlgorithms::pursue,
                                steeringAlgorithms::evade,
                                steeringAlgorithms::maintainRange,
                                steeringAlgorithms::maintainBand};
// Explicit development corpus, not production defaults. Same public data for
// every strategy; the host declares holonomic support/free-space capabilities.
struct Corpus {
    SteeringSettings steering{2,
                              4,
                              .25,
                              2,
                              8,
                              8192,
                              FleeSettings{3},
                              SteeringPredictionSettings{1},
                              SteeringRangeSettings{.75, 1, 1.25, 2}};
    double phase{.5}, step{.125}, latency{.125}, observationLifetime{.5};
    std::uint64_t phases{16}, maximumCommands{16}, credits{1000000};
    double maximumFinalRangeError{.2}, maximumFinalRelativeSpeed{.2};
    MovementChecks checks{65536, 1e-7, 1e-7};
    MovementSequenceLimits sequence{4, 65536, 65536};
    MovementExecutionSettings execution{1e-6, 1e-6, 1e-6, .125, 65536};
};
struct Beacon {
    Vec3 origin, velocity, turnedVelocity;
    double turnAt;
    Vec3 position(double time) const {
        return time <= turnAt ? origin + velocity * time
                              : origin + velocity * turnAt + turnedVelocity * (time - turnAt);
    }
    Vec3 speed(double time) const {
        return time < turnAt ? velocity : turnedVelocity;
    }
};
namespace trace_format {
inline constexpr auto header =
    "phase,time,x,y,z,vx,vy,vz,target_x,target_y,target_z,target_vx,target_vy,target_vz,owner,kind\n";
inline constexpr auto row =
    "%llu,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%u,%d\n";
}
struct Trace {
    bool enabled{};
    std::size_t remaining{};
    void reserve() {
        require(remaining > 0, "trace row limit");
        --remaining;
    }
    void header() {
        if (enabled) {
            reserve();
            require(std::printf("%s", trace_format::header) >= 0, "trace header write");
        }
    }
    void
    row(std::uint64_t phase, const MovementObservation& observed, const Beacon& target, int kind) {
        if (!enabled)
            return;
        reserve();
        const auto p = observed.state.position, v = observed.state.velocity;
        const auto t = target.position(observed.time), w = target.speed(observed.time);
        require(std::printf(trace_format::row,
                            static_cast<unsigned long long>(phase),
                            observed.time,
                            p.x,
                            p.y,
                            p.z,
                            v.x,
                            v.y,
                            v.z,
                            t.x,
                            t.y,
                            t.z,
                            w.x,
                            w.y,
                            w.z,
                            static_cast<unsigned>(observed.owner.has_value()),
                            kind)
                    >= 0,
                "trace row write");
    }
};
struct Proposal {
    MovementState initial, terminal;
    SteeringEvaluation preference;
};
struct Fixture {
    Corpus data;
    rgn_tests::TrackingResource memory;
    bool ground;
    std::string_view strategy;
    Vec3 origin;
    SceneWorld world;
    ForceHost host;
    Beacon beacon;
    std::shared_ptr<const SteeringRegistry> registry;
    NavigationConfiguration configuration;
    NavigationBuilder builder;
    std::shared_ptr<const MovementModel> model;
    WorkBudget navigation, physics;
    WorkContext physical;
    std::uint64_t observationRevision{}, phaseRevision{};
    double maximumVelocityChange{}, largestAccelerationChange{};
    Vec3 previousAcceleration{};
    unsigned reversals{};
    double sumRangeError{}, sumRelativeSpeed{}, maximumRangeError{};
    std::uint64_t samples{};
    bool relative() const {
        return strategy == steeringAlgorithms::maintainRange
               || strategy == steeringAlgorithms::maintainBand;
    }
    double rangeError(const MovementObservation& observed) const {
        const auto distance = (beacon.position(observed.time) - observed.state.position).length();
        const auto& limits = *data.steering.range;
        const auto desired =
            strategy == steeringAlgorithms::maintainBand
                ? std::clamp(distance, limits.minimumDistance, limits.maximumDistance)
                : limits.preferredDistance;
        return std::abs(distance - desired);
    }
    static NavigationConfiguration config(const Corpus& c) {
        NavigationSettings values{std::string(searchAlgorithms::aStar),
                                  {64, 64, 65536},
                                  c.checks,
                                  c.sequence,
                                  c.execution,
                                  65536,
                                  {},
                                  c.steering};
        auto result = NavigationConfigurationBuilder()
                          .common(values, {301, 1})
                          .requestPolicy({})
                          .resolve({302, 1}, 128);
        require(bool(result.configuration), "corpus public configuration");
        return std::move(*result.configuration);
    }
    Fixture(bool supported,
            std::string_view key,
            double shift = 0,
            std::shared_ptr<const SteeringRegistry> shared = std::make_shared<SteeringRegistry>())
        : ground(supported), strategy(key), origin{shift, supported ? 0. : 2., -shift},
          world({{1}, {310, 1}, {0, -10, 0}, {.2, .25, .2}, supported, 0, 20},
                supported
                    ? std::vector<Platform>{{shift - 40, shift + 40, -shift - 40, -shift + 40}}
                    : std::vector<Platform>{}),
          host(world,
               world,
               {1},
               {origin, {}, supported ? std::optional{MovementSupport{1}} : std::nullopt, 0},
               {2,
                1000,
                20,
                20,
                1e-7,
                1e-7,
                1e-7,
                65536,
                supported ? ForceConstraint::support : ForceConstraint::freeSpace,
                1e-7}),
          beacon{origin + Vec3{4, supported ? 0. : .5, 1},
                 {.25, supported ? 0. : .125, .5},
                 {-.25, supported ? 0. : -.125, -.5},
                 4},
          registry(std::move(shared)), configuration(config(data)), navigation(data.credits),
          physics(data.credits), physical{physics, memory} {
        world.domain = Aabb::fromCorners(origin - Vec3{40, 40, 40}, origin + Vec3{40, 40, 40});
        if (strategy == steeringAlgorithms::flee)
            beacon = {origin + Vec3{1, supported ? 0. : .5, 0}, {}, {}, 4};
        if (strategy == steeringAlgorithms::evade)
            beacon = {origin + Vec3{1, supported ? 0. : .5, 0},
                      {-.25, supported ? 0. : .125, .25},
                      {-.25, supported ? 0. : .125, .25},
                      4};
        if (strategy == steeringAlgorithms::matchVelocity)
            beacon = {origin + Vec3{4, 0, 1},
                      {1, supported ? 0. : .25, .5},
                      {-.5, supported ? 0. : -.25, .75},
                      4};
        const auto description = ground ? demo::walking({4, 20, 20, 4}, {1, 0, 0})
                                        : demo::flying({4, 20, 20, 4}, {1, 0, 0}, 40);
        model = MovementBuilder(description).build({311, 1}).model;
        require(bool(model), "host declaration compiled");
        builder.configuration(configuration);
    }
    Proposal preference(bool blend = false, bool expired = false) {
        const auto observed = host.snapshot();
        const auto sampled = observed.time - data.latency;
        const SteeringTargetMotion motion{beacon.speed(sampled),
                                          {320, 1},
                                          {321, ++observationRevision},
                                          sampled,
                                          expired ? sampled
                                                  : observed.time + data.observationLifetime};
        const std::array<SteeringTerm, 2> terms{
            {{strategy, beacon.position(sampled), 1, &motion},
             {steeringAlgorithms::matchVelocity, beacon.position(sampled), 1, &motion}}};
        return preference(
            std::span(terms).first(blend ? 2 : 1), observed, {{320, 1}, observed.time});
    }
    Proposal preference(std::span<const SteeringTerm> terms,
                        const MovementObservation& observed,
                        SteeringEpoch epoch) {
        auto result =
            builder.steer(*registry, terms, observed.state, data.phase, navigation, memory, epoch);
        auto terminal = observed.state;
        if (result.velocity) {
            terminal.velocity = *result.velocity;
            // HOST capability: a full constant-acceleration endpoint, not a
            // kernel prediction applied as a pose. ForceHost integrates forces.
            terminal.position = observed.state.position
                                + (observed.state.velocity + terminal.velocity) * (data.phase * .5);
        }
        require(host.snapshot().state == observed.state && host.snapshot().time == observed.time
                    && host.snapshot().owner == observed.owner,
                "preference has no physical effects");
        return {observed.state, terminal, result};
    }
    MovementSequencePreparation prepare(const Proposal& p,
                                        WorkBudget& work,
                                        std::shared_ptr<const MovementModel> selected = {}) {
        const std::array<MovementPhase, 1> phases{{{selected ? selected : model, {}, data.phase}}};
        return MovementSequenceBuilder()
            .phases(phases)
            .checks(data.checks)
            .limits(data.sequence)
            .prepare(
                {p.initial, p.terminal, {1}}, world, nullptr, {330, ++phaseRevision}, work, memory);
    }
    void runPhase(bool blend = false, Trace* trace = nullptr) {
        realize(preference(blend), trace, relative());
    }
    void realize(const Proposal& p, Trace* trace = nullptr, bool trackRange = false) {
        require(p.preference.velocity.has_value(), "fresh preference ready");
        auto prepared = prepare(p, navigation);
        require(bool(prepared.sequence), "whole-body phase prepared");
        {
            MovementExecution execution(std::move(prepared.sequence),
                                        world,
                                        nullptr,
                                        data.execution,
                                        data.checks,
                                        {340, phaseRevision},
                                        navigation,
                                        memory);
            for (std::uint64_t step = 0; step < data.maximumCommands
                                         && execution.report().phase != ExecutionPhase::completed;
                 ++step) {
                const auto before = host.observe({1}, physical);
                auto next = execution.propose(before, data.step);
                require(bool(next.command), "actual command emitted");
                const auto receipt = host.submit(*next.command, physical);
                require(receipt.status == ExecutionReceiptStatus::applied,
                        "actual force interval accepted");
                execution.acknowledge(receipt);
                const auto after = host.snapshot();
                if (after.time > before.time) {
                    const auto delta = (after.state.velocity - before.state.velocity).length();
                    require(delta <= data.steering.maximumAcceleration * (after.time - before.time)
                                         + data.checks.velocityTolerance,
                            "independent integrated velocity obeys the configured acceleration");
                    require(after.state.velocity.length()
                                <= data.steering.maximumSpeed + data.checks.velocityTolerance,
                            "observed speed obeys configured bound");
                    if (ground)
                        require(after.state.support
                                    && std::abs(after.state.position.y)
                                           < data.checks.positionTolerance,
                                "support remains physical through each interval");
                    if (trace)
                        trace->row(
                            phaseRevision, after, beacon, static_cast<int>(next.command->kind()));
                    if (trackRange) {
                        const auto error = rangeError(after);
                        maximumRangeError = std::max(maximumRangeError, error);
                        sumRangeError += error;
                        sumRelativeSpeed +=
                            (after.state.velocity - beacon.speed(after.time)).length();
                        ++samples;
                    }
                }
            }
            require(execution.report().phase == ExecutionPhase::completed && !host.snapshot().owner,
                    "observed phase completion releases sole authority");
            require((host.snapshot().state.position - p.terminal.position).length()
                            < data.execution.positionTolerance
                        && (host.snapshot().state.velocity - p.terminal.velocity).length()
                               < data.execution.velocityTolerance,
                    "actual force integral reaches the full prepared endpoint");
        }
        const auto change = (p.terminal.velocity - p.initial.velocity).length();
        maximumVelocityChange = std::max(maximumVelocityChange, change);
        const auto acceleration = (p.terminal.velocity - p.initial.velocity) / data.phase;
        largestAccelerationChange =
            std::max(largestAccelerationChange, (acceleration - previousAcceleration).length());
        previousAcceleration = acceleration;
        if (dot(p.initial.velocity, p.terminal.velocity) < 0)
            ++reversals;
        require(memory.live == 0, "completed phase retains no PMR workspace");
    }
    void run(Trace* trace = nullptr) {
        const auto initial = host.snapshot();
        const auto gap = (beacon.position(initial.time) - initial.state.position).length();
        if (trace) {
            trace->header();
            trace->row(0, initial, beacon, -1);
        }
        for (std::uint64_t phase = 0; phase < data.phases; ++phase)
            runPhase(false, trace);
        const auto observed = host.snapshot();
        const auto finalGap = (beacon.position(observed.time) - observed.state.position).length();
        require(observed.time > initial.time && !observed.owner && host.physicsSteps > 0,
                "real positive simulation and released authority");
        if (strategy == steeringAlgorithms::matchVelocity)
            require((observed.state.velocity - beacon.speed(observed.time)).length()
                        < data.execution.velocityTolerance,
                    "actual target velocity matched after its turn");
        if (strategy == steeringAlgorithms::flee)
            require(finalGap >= data.steering.flee->safeDistance
                        && observed.state.velocity.length() < data.execution.velocityTolerance,
                    "static beacon escaped then physically braked");
        if (strategy == steeringAlgorithms::pursue)
            require(finalGap < gap, "finite corpus reduces pursuit gap, not universal convergence");
        if (strategy == steeringAlgorithms::evade)
            require(finalGap > gap,
                    "finite corpus increases evasion distance, not collision avoidance");
        if (relative()) {
            const auto velocityError =
                (observed.state.velocity - beacon.speed(observed.time)).length();
            require(samples > 0 && rangeError(observed) < data.maximumFinalRangeError
                        && velocityError < data.maximumFinalRelativeSpeed,
                    "finite force-host corpus settles relative distance and velocity after turn");
            if (!trace)
                std::printf(
                    "range_observed domain=%s strategy=%.*s interval=%g samples=%llu mean_error=%.9g maximum_error=%.9g final_error=%.9g mean_relative_speed=%.9g final_relative_speed=%.9g\n",
                    ground ? "ground" : "volume",
                    static_cast<int>(strategy.size()),
                    strategy.data(),
                    data.phase,
                    static_cast<unsigned long long>(samples),
                    sumRangeError / samples,
                    maximumRangeError,
                    rangeError(observed),
                    sumRelativeSpeed / samples,
                    velocityError);
        }
        if (!trace)
            std::printf(
                "realized domain=%s strategy=%.*s nav=%llu physics=%llu steps=%llu commands=%llu peak=%zu gap=%.9g final_gap=%.9g reversals=%u velocity_delta=%.9g acceleration_delta=%.9g\n",
                ground ? "ground" : "volume",
                static_cast<int>(strategy.size()),
                strategy.data(),
                static_cast<unsigned long long>(navigation.used()),
                static_cast<unsigned long long>(physics.used()),
                static_cast<unsigned long long>(host.physicsSteps),
                static_cast<unsigned long long>(host.appliedCommands),
                memory.peak,
                gap,
                finalGap,
                reversals,
                maximumVelocityChange,
                largestAccelerationChange);
    }
};

void realizeOffset(bool ground) {
    Fixture f(ground, steeringAlgorithms::maintainRange);
    f.data.steering.range = SteeringRangeSettings{0, 0, 0, .75};
    f.configuration = Fixture::config(f.data);
    f.builder.configuration(f.configuration);
    const auto start = f.host.snapshot();
    const Vec3 offset{1, .25, ground ? 0. : .5};
    const Vec3 drift{.2, ground ? 0. : .1, .05};
    constexpr double yawRate = .2;
    const auto targetAt = [&](const MovementObservation& observed) {
        const double elapsed = observed.time - start.time;
        const double yaw = yawRate * elapsed;
        const SteeringFrameObservation frame{start.state.position + Vec3{2.5, 0, .5}
                                                 + drift * elapsed,
                                             {std::cos(yaw), 0, -std::sin(yaw)},
                                             {0, 1, 0},
                                             drift,
                                             {0, yawRate, 0},
                                             {{320, 1}, observed.time},
                                             {321, ++f.observationRevision}};
        return resolveSteeringOffset(frame, offset, frame.epoch, f.navigation);
    };
    for (std::uint64_t phase = 0; phase < f.data.phases; ++phase) {
        const auto observed = f.host.snapshot();
        const auto target = targetAt(observed);
        require(target.status == SteeringStatus::ready && target.target,
                "sample the offset before each physical phase");
        const auto view = target.target->view();
        const std::array terms{SteeringTerm{f.strategy, view.position, 1, view.motion}};
        const auto proposed = f.preference(terms, observed, {{320, 1}, observed.time});
        f.realize(proposed);
    }
    const auto observed = f.host.snapshot();
    const auto target = targetAt(observed);
    require(target.target && target.target->motion && f.host.physicsSteps > 0 && !observed.owner,
            "observed motion and released authority after steering to the moving point");
    const auto gap = (observed.state.position - target.target->position).length();
    const auto speedError = (observed.state.velocity - target.target->motion->velocity).length();
    require(gap < .2 && speedError < .2, "follow the current offset, not the frame origin");
    std::printf("offset gap=%.6f speed_error=%.6f\n", gap, speedError);
}
void realization() {
    for (bool ground : {true, false})
        for (auto key : strategies) {
            Fixture f(ground, key);
            f.run();
        }
    // Same eight physical seconds and public response time, different phase
    // sampling. Test fixture variants, never an implicit production retry.
    for (bool ground : {true, false})
        for (auto key : {steeringAlgorithms::maintainRange, steeringAlgorithms::maintainBand})
            for (double phase : {.125, .25}) {
                Fixture f(ground, key);
                f.data.phase = phase;
                f.data.phases = static_cast<std::uint64_t>(8 / phase);
                f.run();
            }
}
void composition() {
    auto shared = std::make_shared<SteeringRegistry>();
    Fixture first(true, steeringAlgorithms::pursue, 0, shared),
        second(false, steeringAlgorithms::pursue, 1e6, shared);
    const auto untouched = second.host.snapshot();
    first.runPhase(true);
    require(second.host.snapshot().state == untouched.state
                && second.host.snapshot().time == untouched.time,
            "shared registry never shares body/clock history");
    const auto before = first.host.snapshot();
    second.runPhase(true);
    require(first.host.snapshot().state == before.state
                && first.host.snapshot().time == before.time,
            "translated spatial blend is isolated");
    require(first.host.physicsSteps > 0 && second.host.physicsSteps > 0,
            "blended preferences realized in both physical domains");
}
void refusals() {
    for (bool ground : {true, false}) {
        for (auto key : {steeringAlgorithms::pursue,
                         steeringAlgorithms::maintainRange,
                         steeringAlgorithms::maintainBand}) {
            Fixture f(ground, key);
            const auto before = f.host.snapshot();
            require(f.preference(false, true).preference.status == SteeringStatus::staleTarget,
                    "expired snapshot refuses before movement");
            const auto p = f.preference();
            f.world.physics.obstacles.push_back(
                *Aabb::fromCorners(f.origin + Vec3{.3, -.5, -.5}, f.origin + Vec3{.4, .5, .5}));
            ++f.world.physics.version.revision;
            auto collision = f.prepare(p, f.navigation);
            require(!collision.sequence && collision.refusal == MovementRefusal::collision,
                    "preference cannot bypass body collision");
            f.world.physics.obstacles.clear();
            ++f.world.physics.version.revision;
            auto description = ground ? demo::walking({4, 1, 20, 4}, {1, 0, 0})
                                      : demo::flying({4, 1, 20, 4}, {1, 0, 0}, 40);
            const auto limited = MovementBuilder(description).build({350, 1}).model;
            auto incapable = f.prepare(p, f.navigation, limited);
            require(!incapable.sequence && incapable.refusal == MovementRefusal::acceleration,
                    "host can refuse an unrealizable acceleration");
            require(f.host.snapshot().state == before.state && f.host.snapshot().time == before.time
                        && !f.host.snapshot().owner,
                    "refused preparations have no applied effects");
        }
    }
}
void authority() {
    for (bool ground : {true, false}) {
        for (auto key : {steeringAlgorithms::pursue,
                         steeringAlgorithms::maintainRange,
                         steeringAlgorithms::maintainBand}) {
            Fixture f(ground, key);
            const auto p = f.preference();
            auto prepared = f.prepare(p, f.navigation);
            require(bool(prepared.sequence), "authority fixture prepares");
            MovementExecution execution(std::move(prepared.sequence),
                                        f.world,
                                        nullptr,
                                        f.data.execution,
                                        f.data.checks,
                                        {360, 1},
                                        f.navigation,
                                        f.memory);
            auto begin = execution.propose(f.host.snapshot(), f.data.step);
            require(bool(begin.command), "begin proposal exists");
            const auto receipt = f.host.submit(*begin.command, f.physical);
            execution.acknowledge(
                {receipt.execution, receipt.sequence, ExecutionReceiptStatus::unknown, {}, {}});
            require(execution.pending()
                        && !execution.propose(f.host.snapshot(), f.data.step).command,
                    "unknown receipt prevents second command");
            const auto owned = f.host.snapshot();
            const auto commands = f.host.appliedCommands;
            f.beacon.velocity = {-1, ground ? 0. : .25, 0};
            static_cast<void>(f.preference());
            require(f.host.snapshot().state == owned.state && f.host.snapshot().owner == owned.owner
                        && f.host.appliedCommands == commands,
                    "new target preference cannot mutate engaged command");
            execution.acknowledge(receipt);
            auto advance = execution.propose(f.host.snapshot(), f.data.step);
            require(bool(advance.command), "first finite interval");
            execution.acknowledge(f.host.submit(*advance.command, f.physical));
            const auto moving = f.host.snapshot();
            require(moving.state.velocity.length() > 0, "interruption starts after real effects");
            execution.requestInterruption();
            auto stop = execution.propose(f.host.snapshot(), f.data.step);
            require(stop.command && stop.command->kind() == MovementCommandKind::interrupt,
                    "explicit interruption command");
            execution.acknowledge(f.host.submit(*stop.command, f.physical));
            for (std::uint64_t i = 0; i < f.data.maximumCommands && f.host.stopping(); ++i)
                f.host.safetyTick(f.data.step, f.physical);
            execution.acknowledge(
                f.host.reconcile(stop.command->execution(), stop.command->sequence(), f.physical));
            require(execution.report().phase == ExecutionPhase::interrupted
                        && !f.host.snapshot().owner && f.host.snapshot().time > moving.time
                        && f.host.snapshot().state.velocity == Vec3{},
                    "physical braking resolves authority, not a target snap");
        }
    }
}
void resources() {
    Fixture f(true, steeringAlgorithms::pursue);
    const auto before = f.host.snapshot();
    const auto p = f.preference();
    WorkBudget none(0);
    auto noWork = f.prepare(p, none);
    require(!noWork.sequence && noWork.status == MovementStatus::workLimit,
            "preparation cannot renew navigation credits");
    f.memory.refuse = true;
    auto noMemory = f.prepare(p, f.navigation);
    f.memory.refuse = false;
    require(!noMemory.sequence && noMemory.status == MovementStatus::allocationFailure,
            "allocation refusal is explicit");
    auto prepared = f.prepare(p, f.navigation);
    require(bool(prepared.sequence), "physical quota fixture");
    MovementExecution execution(std::move(prepared.sequence),
                                f.world,
                                nullptr,
                                f.data.execution,
                                f.data.checks,
                                {370, 1},
                                f.navigation,
                                f.memory);
    auto command = execution.propose(before, f.data.step);
    require(bool(command.command), "prepared begin intent");
    WorkBudget empty(0);
    WorkContext physical{empty, f.memory};
    const auto declined = f.host.submit(*command.command, physical);
    require(declined.status == ExecutionReceiptStatus::declined
                && declined.problem.movement == MovementStatus::workLimit
                && f.host.snapshot().state == before.state && f.host.snapshot().time == before.time
                && !f.host.snapshot().owner,
            "exhausted physical grant applies no begin effect");
}
}
int main(int argc, char** argv) {
    try {
        if (argc == 5 && std::string_view(argv[1]) == "trace") {
            const std::string_view domain = argv[2], key = argv[3], raw = argv[4];
            require(domain == "ground" || domain == "volume", "known trace domain");
            require(std::find(strategies.begin(), strategies.end(), key) != strategies.end(),
                    "known trace preference");
            std::size_t rows{};
            const auto parsed = std::from_chars(raw.data(), raw.data() + raw.size(), rows);
            require(parsed.ec == std::errc{} && parsed.ptr == raw.data() + raw.size() && rows > 0,
                    "explicit positive trace row cap");
            Trace trace{true, rows};
            Fixture f(domain == "ground", key);
            f.run(&trace);
            require(std::fflush(stdout) == 0 && !std::ferror(stdout), "trace flush/write failure");
            return 0;
        }
        require(argc == 2, "one realization category");
        const std::string_view name = argv[1];
        if (name == "realization")
            realization();
        else if (name == "composition")
            composition();
        else if (name == "refusals")
            refusals();
        else if (name == "authority")
            authority();
        else if (name == "resources")
            resources();
        else if (name == "offset-ground")
            realizeOffset(true);
        else if (name == "offset-volume")
            realizeOffset(false);
        else
            return 2;
        std::printf("steering realization %s passed\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "steering realization: %s\n", error.what());
        return 1;
    }
}
