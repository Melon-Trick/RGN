// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/navigation.h>
#include <rgn/movement/movement_builder.h>
#include "support/tracking_resource.h"
#include "simulation/scene_world.h"
#include "simulation/movement_descriptions.h"
#include <array>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <limits>
#include <stdexcept>

namespace {
using namespace rgn;
using namespace rgn::studio::simulation;
namespace demo = rgn::studio::simulation::demonstration;
constexpr std::uint64_t credits = 1000000;
constexpr SteeringSettings settings{2, 4, .25, 2, 8, 8192};
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
bool near(Vec3 a, Vec3 b) {
    return (a - b).length() < 1e-12;
}
void expect(const SteeringEvaluation& result, SteeringStatus status) {
    require(result.status == status, "steering status");
    require(bool(result.velocity) == (status == SteeringStatus::ready), "no partial preference");
}
struct Fixture {
    rgn_tests::TrackingResource memory;
    SteeringRegistry registry;
    MovementState observed{{}, {}, {}, 0};
    std::array<SteeringTerm, 1> terms{{{steeringAlgorithms::seek, {10, 0, 0}, 1}}};
    SteeringEvaluation
    evaluate(WorkBudget& work, SteeringSettings limits = settings, double interval = .25) {
        return registry.evaluate(terms, observed, interval, limits, work, memory);
    }
};
NavigationSettings values() {
    return {std::string(searchAlgorithms::aStar),
            {64, 64, 65536},
            {65536, 1e-7, 1e-7},
            {4, 65536, 65536},
            {1e-6, 1e-6, 1e-6, .125, 65536},
            65536,
            {},
            settings};
}
NavigationConfiguration configuration() {
    auto s = values();
    auto result =
        NavigationConfigurationBuilder().common(s, {1, 1}).requestPolicy({}).resolve({2, 1}, 128);
    require(bool(result.configuration), "resolved common settings");
    return std::move(*result.configuration);
}
void composition() {
    Fixture f;
    WorkBudget work(credits);
    auto result = f.evaluate(work);
    expect(result, SteeringStatus::ready);
    require(near(*result.velocity, {1, 0, 0}), "observed acceleration over explicit interval");
    f.terms[0].strategy = steeringAlgorithms::stop;
    f.observed.velocity = {2, 0, 0};
    require(near(*f.evaluate(work).velocity, {1, 0, 0}),
            "stop is bounded deceleration, not instant stop");
    f.observed.velocity = {};
    f.terms[0] = {steeringAlgorithms::arrive, {1.125, 0, 0}, 1};
    require(near(*f.evaluate(work, settings, 1).velocity, {1, 0, 0}),
            "arrival ramp between public radii");
    f.terms[0].target = {.25, 0, 0};
    require(*f.evaluate(work).velocity == Vec3{}, "inside arrival radius");
    f.terms[0] = {steeringAlgorithms::seek, {}, 1};
    require(*f.evaluate(work).velocity == Vec3{}, "coincident target without invented axis");
    f.terms[0].target = {0, 0, 10};
    require(near(*f.evaluate(work).velocity, {0, 0, 1}), "planar world in shared 3D frame");
    f.terms[0].target = {1, 1, 1};
    require(near(*f.evaluate(work).velocity, *Vec3{1, 1, 1}.unit()), "spatial target");
    std::array<SteeringTerm, 2> pair{
        {{steeringAlgorithms::seek, {10, 0, 0}, 1}, {steeringAlgorithms::seek, {0, 0, 10}, 3}}};
    result = f.registry.evaluate(pair, f.observed, 1, settings, work, f.memory);
    require(near(*result.velocity, {.5, 0, 1.5}), "weighted composition reuses primitives");
    pair[0].weight = pair[1].weight = std::numeric_limits<double>::max();
    require(near(*f.registry.evaluate(pair, f.observed, 1, settings, work, f.memory).velocity,
                 {1, 0, 1}),
            "finite large weights do not overflow");
    pair[1].target = {-10, 0, 0};
    require(*f.registry.evaluate(pair, f.observed, 1, settings, work, f.memory).velocity == Vec3{},
            "opposing preferences may cancel without a safety guarantee");
    auto frozen = settings;
    frozen.maximumAcceleration = 0;
    f.observed.velocity = {.5, 0, 0};
    require(*f.evaluate(work, frozen).velocity == f.observed.velocity,
            "zero acceleration explicitly coasts");
    frozen.maximumSpeed = 0;
    f.observed.velocity = {};
    require(*f.evaluate(work, frozen).velocity == Vec3{}, "zero speed configured explicitly");
    require(f.memory.allocations == 0 && !result.configuration,
            "builtins no per-agent heap or fake configuration provenance");
}
void validity() {
    Fixture f;
    WorkBudget work(credits);
    auto s = settings;
    s.slowingRadius = s.arrivalRadius;
    expect(f.evaluate(work, s), SteeringStatus::invalidSettings);
    s = settings;
    s.maximumSpeed = -1;
    expect(f.evaluate(work, s), SteeringStatus::invalidSettings);
    expect(f.evaluate(work, settings, 0), SteeringStatus::invalidInput);
    expect(f.evaluate(work, settings, std::numeric_limits<double>::infinity()),
           SteeringStatus::invalidInput);
    f.observed.velocity = {3, 0, 0};
    require(near(*f.evaluate(work).velocity, {2, 0, 0}),
            "overspeed observation decelerates instead of being snapped");
    f.observed.velocity = {};
    f.terms[0].weight = 0;
    expect(f.evaluate(work), SteeringStatus::invalidInput);
    f.terms[0].strategy = "missing";
    expect(f.evaluate(work), SteeringStatus::unknownStrategy);
    f.terms[0] = {steeringAlgorithms::seek, {std::numeric_limits<double>::quiet_NaN(), 0, 0}, 1};
    expect(f.evaluate(work), SteeringStatus::invalidInput);
    f.terms[0] = {steeringAlgorithms::seek, {10, 0, 0}, -1};
    expect(f.evaluate(work), SteeringStatus::invalidInput);
    expect(f.registry.evaluate({}, f.observed, 1, settings, work, f.memory),
           SteeringStatus::invalidInput);
    require(!f.registry.add("", {})
                && !f.registry.add(std::string(steeringAlgorithms::seek),
                                   [](auto&, auto&, auto&) {
                                       return SteeringVelocity{SteeringStatus::ready, Vec3{}};
                                   }),
            "invalid registration or replacement rejected");
    require(
        f.registry.add(
            "bad", [](auto&, auto&, auto&) { return SteeringVelocity{SteeringStatus::ready, {}}; }),
        "extension registration");
    f.terms[0] = {"bad", {}, 1};
    expect(f.evaluate(work), SteeringStatus::invalidInput);
    f.registry.add("nan", [](auto&, auto&, auto&) {
        return SteeringVelocity{SteeringStatus::ready,
                                Vec3{std::numeric_limits<double>::quiet_NaN(), 0, 0}};
    });
    f.terms[0].strategy = "nan";
    expect(f.evaluate(work), SteeringStatus::invalidInput);
    f.registry.add("enum", [](auto&, auto&, auto&) {
        return SteeringVelocity{static_cast<SteeringStatus>(99), {}};
    });
    f.terms[0].strategy = "enum";
    expect(f.evaluate(work), SteeringStatus::invalidInput);
    f.registry.add("throw", [](auto&, auto&, auto&) -> SteeringVelocity {
        throw std::runtime_error("extension");
    });
    f.terms[0].strategy = "throw";
    expect(f.evaluate(work), SteeringStatus::callbackFailure);
    f.registry.add("large", [](auto&, auto&, auto&) {
        return SteeringVelocity{SteeringStatus::ready, Vec3{4, 0, 0}};
    });
    f.terms[0].strategy = "large";
    require(near(*f.evaluate(work, settings, 1).velocity, {2, 0, 0}),
            "extension capped under common limits");
    f.terms[0] = {steeringAlgorithms::seek, {std::numeric_limits<double>::max(), 0, 0}, 1};
    f.observed.position = {-std::numeric_limits<double>::max(), 0, 0};
    expect(f.evaluate(work), SteeringStatus::numericRange);
}
void resources() {
    Fixture f;
    WorkBudget probe(credits);
    auto success = f.evaluate(probe);
    expect(success, SteeringStatus::ready);
    for (std::uint64_t cap = 0; cap < success.statistics.work; ++cap) {
        WorkBudget exact(cap);
        expect(f.evaluate(exact), SteeringStatus::workLimit);
        require(exact.used() <= cap, "credits never grow");
    }
    WorkBudget exact(success.statistics.work);
    expect(f.evaluate(exact), SteeringStatus::ready);
    auto s = settings;
    s.maximumTerms = 0;
    WorkBudget work(credits);
    expect(f.evaluate(work, s), SteeringStatus::termLimit);
    f.registry.add("scratch", [](auto&, auto&, auto& c) {
        std::pmr::vector<int> data(&c.memory);
        data.resize(8);
        return SteeringVelocity{SteeringStatus::ready, Vec3{1, 0, 0}};
    });
    f.terms[0].strategy = "scratch";
    auto allocated = f.evaluate(work);
    expect(allocated, SteeringStatus::ready);
    require(allocated.statistics.peakBytes > 0 && f.memory.live == 0,
            "scratch reclaimed on success");
    s = settings;
    s.maximumScratchBytes = allocated.statistics.peakBytes;
    expect(f.evaluate(work, s), SteeringStatus::ready);
    --s.maximumScratchBytes;
    expect(f.evaluate(work, s), SteeringStatus::memoryLimit);
    require(f.memory.live == 0, "scratch quota failure reclaimed");
    f.memory.refuse = true;
    expect(f.evaluate(work), SteeringStatus::allocationFailure);
    f.memory.refuse = false;
    f.registry.add("ignored", [](auto&, auto&, auto& c) {
        static_cast<void>(c.work.consume(c.work.limit()));
        return SteeringVelocity{SteeringStatus::ready, Vec3{}};
    });
    f.terms[0].strategy = "ignored";
    WorkBudget small(5);
    expect(f.evaluate(small), SteeringStatus::workLimit);
    f.registry.add("ignored-memory", [](auto&, auto&, auto& c) {
        try {
            static_cast<void>(c.memory.allocate(1));
        } catch (const std::bad_alloc&) {}
        return SteeringVelocity{SteeringStatus::ready, Vec3{}};
    });
    f.terms[0].strategy = "ignored-memory";
    s = settings;
    s.maximumScratchBytes = 0;
    expect(f.evaluate(work, s), SteeringStatus::memoryLimit);
    f.registry.add("recursive", [&](auto&, auto&, auto& c) {
        static_cast<void>(f.registry.evaluate(f.terms, f.observed, 1, settings, c.work, c.memory));
        return SteeringVelocity{SteeringStatus::ready, Vec3{}};
    });
    f.terms[0].strategy = "recursive";
    expect(f.evaluate(work), SteeringStatus::invalidInput);
    f.registry.add("mutate", [&](auto&, auto&, auto&) {
        static_cast<void>(f.registry.add("nested", {}));
        return SteeringVelocity{SteeringStatus::ready, Vec3{}};
    });
    f.terms[0].strategy = "mutate";
    expect(f.evaluate(work), SteeringStatus::invalidInput);
    f.terms[0].strategy = steeringAlgorithms::seek;
    expect(f.evaluate(work), SteeringStatus::ready);
    require(f.memory.live == 0, "failed evaluation retains no state");
}
void configurationTests() {
    auto common = values();
    NavigationOverrides profile, request;
    profile.steering = settings;
    profile.steering->maximumSpeed = 1;
    request.steering = settings;
    request.steering->maximumSpeed = .5;
    NavigationOverridePolicy policy{};
    policy.steering = true;
    auto b = NavigationConfigurationBuilder()
                 .common(common, {1, 1})
                 .profile(profile, {3, 1})
                 .requestPolicy(policy);
    auto resolved = b.resolve({4, 1}, 128);
    require(resolved.configuration
                && resolved.configuration->origins().steering == ConfigurationOrigin::profile,
            "profile section origin");
    auto c = *resolved.configuration;
    auto newer = b.request(request, {5, 1}).resolve({6, 1}, 128);
    require(newer.configuration && newer.configuration->values().steering->maximumSpeed == .5
                && newer.configuration->origins().steering == ConfigurationOrigin::request,
            "request whole replacement");
    profile.steering->maximumSpeed = 10;
    common.steering->maximumSpeed = 20;
    require(c.values().steering->maximumSpeed == 1, "immutable profile snapshot");
    require(b.requestPolicy({}).resolve({7, 1}, 128).status
                == ConfigurationStatus::forbiddenOverride,
            "request override requires permission even equal");
    auto restricted =
        NavigationConfigurationBuilder().base(c).requestPolicy({}).resolve({8, 1}, 128);
    require(restricted.configuration && !restricted.configuration->requestPolicy().steering,
            "base restricts permission");
    require(NavigationConfigurationBuilder()
                    .base(*restricted.configuration)
                    .requestPolicy(policy)
                    .resolve({9, 1}, 128)
                    .status
                == ConfigurationStatus::forbiddenOverride,
            "base cannot escalate permission");
    common.steering->maximumAcceleration = -1;
    require(b.requestPolicy(policy).resolve({10, 1}, 128).status
                == ConfigurationStatus::invalidSettings,
            "invalid masked common still fails");
    Fixture f;
    WorkBudget work(credits);
    NavigationBuilder root;
    expect(root.steer(f.registry, f.terms, f.observed, 1, work, f.memory),
           SteeringStatus::invalidSettings);
    root.configuration(c);
    auto a = root.steer(f.registry, f.terms, f.observed, 1, work, f.memory);
    expect(a, SteeringStatus::ready);
    require(a.configuration == SourceRevision{4, 1} && near(*a.velocity, {1, 0, 0}),
            "root consumes profile snapshot and stamps actual provenance");
    NavigationBuilder other;
    other.configuration(*newer.configuration);
    auto second = other.steer(f.registry, f.terms, f.observed, 1, work, f.memory);
    require(near(*second.velocity, {.5, 0, 0})
                && near(*root.steer(f.registry, f.terms, f.observed, 1, work, f.memory).velocity,
                        {1, 0, 0}),
            "interleaved profiles share registry without agent state");
    f.registry.add("root-reentry", [&](auto&, auto&, auto& context) {
        static_cast<void>(
            root.steer(f.registry, f.terms, f.observed, 1, context.work, context.memory));
        return SteeringVelocity{SteeringStatus::ready, Vec3{}};
    });
    f.terms[0].strategy = "root-reentry";
    expect(root.steer(f.registry, f.terms, f.observed, 1, work, f.memory),
           SteeringStatus::invalidInput);
}
struct IntegrationMetrics {
    std::uint64_t steps{}, work{}, commands{};
    std::size_t peakBytes{};
};
IntegrationMetrics integration() {
    IntegrationMetrics metrics;
    for (const bool ground : {true, false}) {
        rgn_tests::TrackingResource memory;
        auto config = configuration();
        SteeringRegistry registry;
        NavigationBuilder root;
        root.configuration(config);
        SceneWorld world{{{1}, {40, 1}, {0, -10, 0}, {.2, .25, .2}, ground, 0, 20},
                         ground ? std::vector<Platform>{{-10, 10, -10, 10}}
                                : std::vector<Platform>{}};
        const Vec3 initialPosition = ground ? Vec3{} : Vec3{0, 2, 0};
        MovementState initial{
            initialPosition, {}, ground ? std::optional{MovementSupport{1}} : std::nullopt, 0};
        const Vec3 target = initialPosition + (ground ? Vec3{10, 0, 0} : Vec3{10, 10, 10});
        const auto direction = *(target - initialPosition).unit();
        ForceHost host{world,
                       world,
                       {1},
                       initial,
                       {2,
                        1000,
                        20,
                        20,
                        1e-7,
                        1e-7,
                        1e-7,
                        65536,
                        ground ? ForceConstraint::support : ForceConstraint::freeSpace,
                        1e-7}};
        WorkBudget work(credits), physics(credits);
        WorkContext physical{physics, memory};
        const auto description = ground ? demo::walking({4, 20, 20, 4}, {1, 0, 0})
                                        : demo::flying({4, 20, 20, 4}, {1, 0, 0}, 40);
        const auto model = MovementBuilder(description).build({41, 1}).model;
        require(bool(model), "host-supplied model");
        for (std::uint64_t phase = 0; phase < 3; ++phase) {
            const auto before = host.observe({1}, physical);
            const auto strategy = phase == 0   ? steeringAlgorithms::seek
                                  : phase == 1 ? steeringAlgorithms::arrive
                                               : steeringAlgorithms::stop;
            const auto localTarget =
                phase == 1
                    ? before.state.position
                          + direction * ((settings.arrivalRadius + settings.slowingRadius) * .5)
                    : target;
            const std::array<SteeringTerm, 1> terms{{{strategy, localTarget, 1}}};
            const auto preference = root.steer(registry, terms, before.state, .5, work, memory);
            expect(preference, SteeringStatus::ready);
            require(!host.snapshot().owner && host.snapshot().state == before.state,
                    "evaluation has no world effects");
            // Development HOST realization: this host supports holonomic
            // constant acceleration. It explicitly supplies the full endpoint
            // and retains its known contact/posture. This is not kernel inference
            // for arbitrary dash/jump/terrain or a new canonical graph identity.
            auto terminal = before.state;
            terminal.velocity = *preference.velocity;
            terminal.position =
                before.state.position + (before.state.velocity + terminal.velocity) * .25;
            const std::array<MovementPhase, 1> phases{{{model, {}, .5}}};
            const auto prepare = [&] {
                return MovementSequenceBuilder()
                    .phases(phases)
                    .checks(config.values().checks)
                    .limits(config.values().sequence)
                    .prepare({before.state, terminal, {1}},
                             world,
                             nullptr,
                             {42, phase + 1},
                             work,
                             memory);
            };
            if (!phase) {
                world.physics.obstacles.push_back(*Aabb::fromCorners(
                    initialPosition + Vec3{.3, -.2, -.2}, initialPosition + Vec3{.4, .6, .6}));
                auto blocked = prepare();
                require(blocked.status == MovementStatus::refused
                            && blocked.refusal == MovementRefusal::collision && !blocked.sequence,
                        "preference never certifies collision freedom");
                world.physics.obstacles.clear();
                auto limited = description;
                limited.limits.maximumAcceleration = 1;
                auto incapable = MovementBuilder(limited).build({43, 1}).model;
                auto refusal = prepareMovement(*incapable,
                                               {before.state, terminal, {1}, .5},
                                               world,
                                               config.values().checks,
                                               work,
                                               memory);
                require(refusal.status == MovementStatus::refused
                            && refusal.refusal == MovementRefusal::acceleration,
                        "host model may refuse a preference");
            }
            auto prepared = prepare();
            require(prepared.status == MovementStatus::ready && prepared.sequence,
                    "shared physical preparation");
            MovementExecution execution(std::move(prepared.sequence),
                                        world,
                                        nullptr,
                                        config.values().execution,
                                        config.values().checks,
                                        {44, phase + 1},
                                        work,
                                        memory);
            for (unsigned tick = 0;
                 tick < 16 && execution.report().phase != ExecutionPhase::completed;
                 ++tick) {
                auto command = execution.propose(host.observe({1}, physical), .125);
                require(bool(command.command), "existing authority emits actual command");
                const auto applications = host.appliedCommands;
                const auto owner = host.snapshot().owner;
                expect(root.steer(registry, terms, host.snapshot().state, .5, work, memory),
                       SteeringStatus::ready);
                require(host.appliedCommands == applications && host.snapshot().owner == owner,
                        "new preference does not mutate pending/owned movement");
                const auto receipt = host.submit(*command.command, physical);
                require(receipt.status == ExecutionReceiptStatus::applied,
                        "force integration accepts command");
                execution.acknowledge(receipt);
            }
            require(execution.report().phase == ExecutionPhase::completed && !host.snapshot().owner,
                    "observed terminal releases sole authority");
            require((host.snapshot().state.position - terminal.position).length() < 1e-6
                        && (host.snapshot().state.velocity - terminal.velocity).length() < 1e-6,
                    "applied forces reach requested full endpoint");
        }
        require(host.physicsSteps == 12 && host.snapshot().state.velocity.length() < 1e-6,
                "seek, arrival ramp and stop realized through three explicit horizons");
        metrics.steps += host.physicsSteps;
        metrics.commands += host.appliedCommands;
        metrics.work += work.used();
        metrics.peakBytes = std::max(metrics.peakBytes, memory.peak);
    }
    return metrics;
}
}
int main(int argc, char** argv) {
    try {
        if (argc == 3 && std::string_view(argv[1]) == "profile") {
            std::size_t repetitions{};
            const std::string_view raw = argv[2];
            const auto parsed = std::from_chars(raw.data(), raw.data() + raw.size(), repetitions);
            if (parsed.ec != std::errc{} || parsed.ptr != raw.data() + raw.size() || !repetitions
                || repetitions > 1000000)
                return 2;
            IntegrationMetrics total;
            for (std::size_t i = 0; i < repetitions; ++i) {
                const auto m = integration();
                total.steps += m.steps;
                total.commands += m.commands;
                total.work += m.work;
                total.peakBytes = std::max(total.peakBytes, m.peakBytes);
            }
            std::printf("pairs=%zu steps=%llu commands=%llu work=%llu peak_pmr=%zu\n",
                        repetitions,
                        static_cast<unsigned long long>(total.steps),
                        static_cast<unsigned long long>(total.commands),
                        static_cast<unsigned long long>(total.work),
                        total.peakBytes);
            return 0;
        }
        if (argc != 2)
            return 2;
        const std::string_view category = argv[1];
        if (category == "composition")
            composition();
        else if (category == "validity")
            validity();
        else if (category == "resources")
            resources();
        else if (category == "configuration")
            configurationTests();
        else if (category == "integration")
            integration();
        else
            return 2;
        std::printf("steering %s passed\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
