// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "yaw_execution_model.h"
#include "simulation/force_host.h"
#include "simulation/force_steering_world.h"
#include "simulation/linear_neighbor.h"
#include "simulation/movement_descriptions.h"
#include "navigation/journey.h"
#include <rgn/movement/movement_builder.h>
#include <rgn/motion/flock.h>
#include <rgn/motion/formation.h>
#include <rgn/motion/passing_side.h>
#include <rgn/motion/steering_section.h>
#include <rgn/motion/steering_field.h>
#include <rgn/motion/surface_steering.h>
#include <rgn/motion/traffic_steering.h>
#include <rgn/motion/queue.h>
#include <rgn/motion/yield.h>
#include <rgn/navigation/navigation.h>
#include <array>
#include <bit>
#include <charconv>
#include <cstdio>
#include <functional>
#include <string_view>

namespace {
using namespace rgn;
using namespace rgn::studio;
using namespace rgn::studio::simulation;
using rgn::studio::tests::YawExecutionModel;
constexpr std::uint64_t credits = 1000000;
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
struct Memory final : std::pmr::memory_resource {
    std::size_t live{}, peak{};
    bool refuse{};
    void* do_allocate(std::size_t n, std::size_t a) override {
        if (refuse)
            throw std::bad_alloc();
        auto p = std::pmr::new_delete_resource()->allocate(n, a);
        live += n;
        peak = std::max(peak, live);
        return p;
    }
    void do_deallocate(void* p, std::size_t n, std::size_t a) override {
        std::pmr::new_delete_resource()->deallocate(p, n, a);
        live -= n;
    }
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this == &other;
    }
};
struct Contacts final : GroundContacts {
    double plane() const noexcept override {
        return -100;
    }
    std::optional<MovementSupport> contact(Vec3, Vec3) const override {
        return {};
    }
    bool covers(const Aabb&) const override {
        return false;
    }
};
struct World final : BoxBodyWorld {
    World(Vec3 gravity) : BoxBodyWorld({1}, {110, 1}, gravity, {.2, .2, .2}, false, -100, 24) {}
    std::function<std::optional<MovementBodyCheck>(MovementTrajectory&, WorkContext&)> hook;
    std::uint64_t actualCalls{};
    MovementBodyCheck
    validateActual(MovementBody body, MovementTrajectory& path, WorkContext& c) override {
        ++actualCalls;
        if (hook)
            if (auto result = hook(path, c))
                return *result;
        return BoxBodyWorld::validateActual(body, path, c);
    }
};
ForceBodySettings settings(double force = 1000,
                           double braking = 4,
                           ForceConstraint mode = ForceConstraint::freeSpace) {
    return {2, force, 20, braking, 1e-7, 1e-7, 1e-7, 1 << 16, mode, 1e-7};
}
struct Fixture {
    Memory memory;
    World world;
    Contacts contacts;
    MovementState initial;
    ForceBodySettings config;
    std::optional<LinearNeighbor> neighbor;
    ForceHost host;
    std::shared_ptr<const MovementModel> model;
    WorkBudget navigation{credits}, physics{credits};
    WorkContext physical{physics, memory};
    std::optional<MovementExecution> execution;
    std::optional<MovementCommand> stop;
    Fixture(Vec3 velocity = {2, 1, -1},
            Vec3 gravity = {0, -10, 0},
            ForceBodySettings config = settings(),
            std::optional<LinearNeighborSettings> external = {})
        : world(gravity), initial{{0, 5, 0}, velocity, {}, 0}, config(config),
          neighbor(external ? std::optional<LinearNeighbor>(
                                  std::in_place, world.shape, std::move(*external))
                            : std::nullopt),
          host(world,
               contacts,
               {1},
               initial,
               config,
               nullptr,
               nullptr,
               neighbor ? &*neighbor : nullptr),
          model(MovementBuilder(demonstration::flying({100, 100, 100, 10}, {1, 0, 0}, 100))
                    .build({111, 1})
                    .model) {}
    ExecutionReceipt begin(bool arrival = false) {
        const MovementState terminal{initial.position
                                         + (arrival ? Vec3{8, 2, 2} : initial.velocity * 2),
                                     arrival ? Vec3{} : initial.velocity,
                                     {},
                                     0};
        return beginTo(terminal);
    }
    ExecutionReceipt beginTo(const MovementState& terminal) {
        auto prepared = prepareMovement(
            *model, {initial, terminal, {1}, 2}, world, {1 << 16, 1e-7, 1e-7}, navigation, memory);
        require(prepared.candidate.has_value(), "host fixture candidate");
        execution.emplace(model,
                          *prepared.candidate,
                          world,
                          MovementExecutionSettings{1e-6, 1e-6, 1e-6, .125, 1 << 16},
                          SourceRevision{112, 1},
                          navigation,
                          memory);
        const auto p = execution->propose(host.observe({1}, physical), .125);
        require(bool(p.command), "host begin intent");
        const auto receipt = host.submit(*p.command, physical);
        execution->acknowledge(receipt);
        return receipt;
    }
    void requestStop() {
        execution->requestInterruption();
        const auto before = host.snapshot();
        const auto p = execution->propose(before, .125);
        require(p.command && p.command->kind() == MovementCommandKind::interrupt,
                "same protocol stop intent");
        stop = p.command;
        const auto receipt = host.submit(*stop, physical);
        execution->acknowledge(receipt);
        require(receipt.status == ExecutionReceiptStatus::unknown
                    && host.snapshot().state == before.state && host.snapshot().owner,
                "intent is not instant stopping");
    }
    void finishStop(double step = .125) {
        for (unsigned i = 0; i < 10000 && host.stopping(); ++i) {
            host.safetyTick(step, physical);
            require(host.appliedForce().length() <= config.maximumForce,
                    "actual free actuator bound");
            execution->acknowledge(host.reconcile(stop->execution(), stop->sequence(), physical));
        }
        require(execution->report().phase == ExecutionPhase::interrupted && !host.snapshot().owner
                    && host.snapshot().state.velocity == Vec3{},
                "observed finite airborne release");
    }
};
void stopping() {
    for (Vec3 velocity : std::array{Vec3{2, 0, 0}, Vec3{3, 4, 0}, Vec3{1, 2, 3}, Vec3{-2, -3, 1}}) {
        Fixture f(velocity);
        require(f.begin().status == ExecutionReceiptStatus::applied, "free body admitted");
        f.requestStop();
        const auto before = f.host.snapshot();
        f.finishStop();
        const auto after = f.host.snapshot();
        const auto time = velocity.length() / f.config.brakingAcceleration;
        require(std::abs(after.time - before.time - time) <= 1e-7
                    && (after.state.position - (before.state.position + velocity * (time * .5)))
                               .length()
                           <= 1e-7,
                "Newton stopping event and independent position integral");
        require(!after.state.support && after.state.position != before.state.position,
                "airborne braking is finite displacement");
        require(f.world.actualCalls == f.host.physicsSteps + 1,
                "one complete preflight plus validation of every physical step");
        require(f.host.appliedForce() == f.world.gravity() * (-f.config.mass),
                "holding force already selected at interruption release");
    }
}

LinearNeighborSettings externalSettings() {
    return {{2},
            {121, 1},
            122,
            {2.8, 5, 0},
            {0, 0, .125},
            BodyBoxes(Vec3{.2, .2, .2}),
            Aabb::fromCorners({-20, -20, -20}, {20, 20, 20}),
            {},
            {2, 2, 65536},
            {3, .25, 1, .04, {0, 1, 0}, 1e-10, 1e-5, 1e-9},
            {{123, 1}, 1e-6, 1, 65536, 16},
            .25};
}

LinearNeighborSettings localNeighbor(bool ground, std::optional<double> until, double distance) {
    auto settings = externalSettings();
    settings.initial = {distance, ground ? 0. : 5., 0};
    settings.observationsUntil = until;
    settings.population.horizon = 1.5;
    settings.population.maximumActorSpeed = 2;
    return settings;
}

struct LocalSetup {
    Vec3 gravity{0, -10, 0}, velocity{};
    double maximumForce{1000};
    std::optional<SteeringRangeSettings> range{};
    std::optional<MovementAnchorBoundary> anchorBoundary{};
    std::optional<FleeSettings> flee{};
    double peerDistance{6};
    const ForceTraceGuard* traceGuard{};
    std::optional<SteeringPlaneSettings> plane{};
    std::size_t maximumNeighbors{1};
};

struct LocalFixture {
    explicit LocalFixture(bool ground,
                          std::optional<double> until = {},
                          double edge = 12,
                          LocalSetup setup = {})
        : scene(BoxBodyWorld({1}, source, setup.gravity, {.2, .2, .2}, false, 0, 24),
                ground ? std::vector<Platform>{{-12, edge, -12, 12}} : std::vector<Platform>{},
                setup.anchorBoundary),
          neighbor(scene.physics.shape, localNeighbor(ground, until, setup.peerDistance)),
          traceGuard(setup.traceGuard ? *setup.traceGuard : neighbor),
          host(scene,
               scene,
               {1},
               {{0, ground ? 0. : 5., 0},
                setup.velocity,
                ground ? std::optional{MovementSupport{1}} : std::nullopt,
                0},
               settings(setup.maximumForce,
                        4,
                        ground ? ForceConstraint::support : ForceConstraint::freeSpace),
               nullptr,
               nullptr,
               &traceGuard,
               ForceLocalSettings{frame, 124, 1}),
          world(host),
          model(MovementBuilder(ground ? demonstration::walking({4, 10, 6, 2}, {1, 0, 0})
                                       : demonstration::flying({4, 10, 6, 2}, {1, 0, 0}, 20))
                    .build({125, 1})
                    .model) {
        require(bool(model), "construct local movement model");
        configuration = configurationFor(setup);
        builder.body({1}, world).configuration(*configuration);
        intent.target.position = {4, ground ? 0. : 5., 0};
        intent.linear = steeringAlgorithms::seek;
        if (ground)
            plane = AvoidanceVelocityPlane{{0, 1, 0}, 0, 0};
    }
    static NavigationConfiguration configurationFor(const LocalSetup& setup) {
        NavigationSettings settings{
            std::string(searchAlgorithms::aStar),
            {1, 1, 8192},
            {65536, 1e-7, 1e-7},
            {2, 65536, 65536},
            {1e-6, 1e-6, 1e-6, .125, 65536},
            65536,
            {},
            SteeringSettings{1.5,
                             8,
                             0,
                             1,
                             setup.plane ? 2U : 1U,
                             0,
                             setup.flee,
                             {},
                             setup.range,
                             {},
                             {},
                             setup.plane},
            {},
            {},
            AvoidancePhaseSettings{frame, 1e-6, setup.maximumNeighbors, 16}};
        auto result = NavigationConfigurationBuilder()
                          .common(settings, {126, 1})
                          .requestPolicy({})
                          .resolve({127, 1}, 32);
        require(result.configuration.has_value(), "configure local force steering");
        return std::move(*result.configuration);
    }
    AvoidancePopulationBuild population() {
        WorkContext scratch{navigation, memory};
        return traceGuard.sample(host.snapshot(), scratch);
    }
    SteeringExecutionBuild prepare(const AvoidancePhaseInput& input) {
        return builder.buildSteeringExecution(execution,
                                              world,
                                              model,
                                              registry,
                                              intent,
                                              host.snapshot(),
                                              .5,
                                              grant,
                                              navigation,
                                              memory,
                                              &input,
                                              world.boundaryPermit());
    }
    SteeringExecutionContinuation continuePhase(bool retain) {
        const auto before = host.snapshot();
        const auto sample = population();
        require(sample.population.has_value(), "resample the local neighborhood");
        const AvoidancePhaseInput input{*sample.population, 0, {}, nullptr, true, plane};
        return builder.continueSteeringExecution(*execution,
                                                 world,
                                                 model,
                                                 registry,
                                                 intent,
                                                 before,
                                                 .5,
                                                 &input,
                                                 retain ? world.boundaryPermit() : std::nullopt);
    }
    void settle(const MovementCommand& command, ExecutionEvent event) {
        const auto receipt = host.submit(command, physical);
        if (receipt.status != ExecutionReceiptStatus::applied)
            std::fprintf(stderr,
                         "local command kind=%d issue=%d status=%d refusal=%d\n",
                         int(command.kind()),
                         int(receipt.problem.issue),
                         int(receipt.problem.movement),
                         int(receipt.problem.refusal));
        require(receipt.status == ExecutionReceiptStatus::applied
                    && execution->acknowledge(receipt).event == event,
                "settle the force command");
    }
    void tick(ExecutionEvent event) {
        const auto proposal = execution->propose(host.snapshot(), .125);
        require(proposal.command.has_value(), "local force command");
        settle(*proposal.command, event);
    }
    void advancePhase(bool retained) {
        for (unsigned step = 0; step < 4; ++step)
            tick(step == 3 && !retained ? ExecutionEvent::completed : ExecutionEvent::advanced);
    }
    void firstPhase() {
        const auto sample = population();
        require(sample.population.has_value(), "fresh first population");
        const AvoidancePhaseInput input{*sample.population, 0, {}, nullptr, true, plane};
        const auto built = prepare(input);
        if (built.status != MovementStatus::ready)
            std::fprintf(stderr,
                         "local prepare status=%d refusal=%d\n",
                         int(built.status),
                         int(built.refusal));
        require(built.status == MovementStatus::ready, "prepare retained force phase");
        tick(ExecutionEvent::began);
        advancePhase(true);
        require(host.snapshot().time == .5 && host.snapshot().owner == grant
                    && host.snapshot().state.velocity.length() > 0,
                "moving body keeps the original force authority at the boundary");
    }
    MovementCommand stop() {
        const auto next = execution->propose(host.snapshot(), .125);
        require(next.command && next.command->kind() == MovementCommandKind::interrupt,
                "retained force stop is explicit");
        const auto receipt = host.submit(*next.command, physical);
        require(receipt.status == ExecutionReceiptStatus::unknown
                    && execution->acknowledge(receipt).event == ExecutionEvent::awaitingReceipt,
                "interruption waits for the physical fallback");
        return *next.command;
    }

    static constexpr SourceRevision frame{123, 1};
    static constexpr SourceRevision grant{128, 1};
    static constexpr SourceRevision source{110, 1};
    Memory memory;
    SceneWorld scene;
    LinearNeighbor neighbor;
    const ForceTraceGuard& traceGuard;
    ForceHost host;
    ForceSteeringWorld world;
    std::shared_ptr<const MovementModel> model;
    WorkBudget navigation{credits}, physics{credits};
    WorkContext physical{physics, memory};
    SteeringRegistry registry;
    SteeringComposition intent{};
    std::optional<AvoidanceVelocityPlane> plane;
    std::optional<NavigationConfiguration> configuration;
    NavigationBuilder builder;
    std::optional<MovementExecution> execution;
};

void localContinuation(bool ground) {
    LocalFixture fixture(ground);
    fixture.firstPhase();
    const auto boundary = fixture.host.snapshot();
    fixture.intent.target.position = boundary.state.position + Vec3{0, ground ? 0. : 4., 4};
    const auto sample = fixture.population();
    require(sample.population.has_value(), "refresh the neighbor at the physical boundary");
    const AvoidancePhaseInput input{*sample.population, 0, {}, nullptr, true, fixture.plane};
    const auto next = fixture.builder.continueSteeringExecution(*fixture.execution,
                                                                fixture.world,
                                                                fixture.model,
                                                                fixture.registry,
                                                                fixture.intent,
                                                                boundary,
                                                                .5,
                                                                &input);
    require(next.preparation.status == MovementStatus::ready && next.proposal.command
                && next.proposal.command->execution() == LocalFixture::grant,
            "the new target prepares under the original force authority");
    fixture.settle(*next.proposal.command, ExecutionEvent::began);
    for (unsigned i = 0; i < 3; ++i)
        fixture.tick(ExecutionEvent::advanced);
    fixture.tick(ExecutionEvent::completed);
    const auto end = fixture.host.snapshot();
    require(!end.owner && end.time == 1 && bool(end.state.support) == ground
                && end.state.position.z > .1 && fixture.host.physicsSteps == 8,
            "two real force phases change direction and settle");
    std::printf("local studio time=%.6f position=(%.6f,%.6f,%.6f)\n",
                end.time,
                end.state.position.x,
                end.state.position.y,
                end.state.position.z);
}

void localFallback(bool ground, bool revoked) {
    LocalFixture fixture(ground, .25);
    fixture.firstPhase();
    const auto boundary = fixture.host.snapshot();
    require(!fixture.population().population, "the next neighbor sample is unavailable");
    const auto next = fixture.builder.continueSteeringExecution(*fixture.execution,
                                                                fixture.world,
                                                                fixture.model,
                                                                fixture.registry,
                                                                fixture.intent,
                                                                boundary,
                                                                .5);
    require(next.preparation.status == MovementStatus::missingData && !next.proposal.command,
            "a lost snapshot refuses the next phase before effects");
    if (revoked)
        fixture.neighbor.revokeBounds();
    const auto stop = fixture.stop();
    if (revoked) {
        bool failed = false;
        try {
            fixture.host.safetyTick(.125, fixture.physical);
        } catch (const std::runtime_error&) {
            failed = true;
        }
        const auto after = fixture.host.snapshot();
        require(failed && after.state == boundary.state && after.time == boundary.time
                    && after.owner == boundary.owner
                    && fixture.host.physicsProblem().movement == MovementStatus::stale,
                "revocation prevents reuse of the retained proof and physical effects");
        return;
    }
    for (unsigned i = 0; i < 8 && fixture.host.snapshot().owner; ++i)
        fixture.host.safetyTick(.125, fixture.physical);
    const auto receipt =
        fixture.host.reconcile(stop.execution(), stop.sequence(), fixture.physical);
    const auto end = fixture.host.snapshot();
    require(fixture.execution->acknowledge(receipt).event == ExecutionEvent::interrupted
                && end.state.velocity == Vec3{} && !end.owner && bool(end.state.support) == ground
                && end.state.position.x > boundary.state.position.x && end.time > boundary.time
                && end.time < 1.25,
            "the retained force brake moves, stops, and settles before its deadline");
    std::printf("local studio stop time=%.6f brake_distance=%.6f\n",
                end.time,
                end.state.position.x - boundary.state.position.x);
}

void localBrakeRefusal() {
    LocalFixture fixture(true, {}, .5);
    const auto sample = fixture.population();
    require(sample.population.has_value(), "fresh population on the short support");
    const AvoidancePhaseInput input{*sample.population, 0, {}, nullptr, true, fixture.plane};
    const auto before = fixture.host.snapshot();
    const auto result = fixture.prepare(input);
    require(result.status == MovementStatus::unsupported && !fixture.execution
                && fixture.host.snapshot().state == before.state && !fixture.host.snapshot().owner,
            "a nominal phase with insufficient braking support is refused before effects");
}

struct HoverFixture {
    explicit HoverFixture(Vec3 offset = {},
                          Vec3 velocity = {},
                          Vec3 gravity = {0, -10, 0},
                          double maximumForce = 1000)
        : local(
              false,
              {},
              12,
              LocalSetup{gravity, velocity, maximumForce, SteeringRangeSettings{0, 0, radius, 1}}),
          reference{local.host.snapshot().state.position + offset} {
        local.intent.linear.reset();
        local.intent.radial = steeringAlgorithms::maintainBand;
        observeReference();
    }
    void observeReference() {
        const auto observed = local.host.snapshot();
        reference.motion = SteeringTargetMotion{{},
                                                LocalFixture::frame,
                                                {129, observed.version},
                                                observed.time,
                                                observed.time,
                                                SteeringTargetTimeModel::instantaneous};
        local.intent.target = reference.view();
    }
    SteeringExecutionBuild prepare() {
        const auto sample = local.population();
        require(sample.population.has_value(), "hover starts from a current neighborhood");
        const AvoidancePhaseInput input{*sample.population, 0, {}, nullptr, true, {}};
        return local.prepare(input);
    }
    SteeringExecutionContinuation continuation(bool retain) {
        return local.continuePhase(retain);
    }
    void advance(bool retained) {
        local.advancePhase(retained);
    }
    static constexpr double radius = .125;
    LocalFixture local;
    SteeringTargetObservation reference;
};

void hoverStationary() {
    for (const auto gravity : {Vec3{0, -10, 0}, Vec3{2, -8, 4}}) {
        HoverFixture f({}, {}, gravity);
        const auto before = f.local.host.snapshot();
        const auto built = f.prepare();
        require(built.status == MovementStatus::ready && built.preference.velocity == Vec3{}
                    && !f.local.host.snapshot().owner && f.local.host.appliedCommands == 0,
                "holding a point still requires read-only preparation");
        f.local.tick(ExecutionEvent::began);
        f.advance(true);
        require(f.local.host.snapshot().owner == LocalFixture::grant,
                "hover retains authority at the first observed boundary");
        f.observeReference();
        const auto next = f.continuation(false);
        require(next.preparation.status == MovementStatus::ready && next.proposal.command
                    && next.proposal.command->execution() == LocalFixture::grant,
                "a fresh hover phase reuses the same authority");
        f.local.settle(*next.proposal.command, ExecutionEvent::began);
        f.advance(false);
        auto held = f.local.host.snapshot();
        require(held.state == before.state && held.time == 1 && !held.owner
                    && f.local.host.appliedForce() == gravity * -2
                    && f.local.host.physicsSteps == 8,
                "eight physical steps preserve the point with real gravity compensation");
        f.local.host.idleTick(.125, f.local.physical);
        held = f.local.host.snapshot();
        require(held.state == before.state && held.time == 1.125 && !held.owner,
                "the host can still compensate gravity at the observed release position");
    }
}

void hoverRecovery() {
    for (const auto axis : {Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, 0, -1}}) {
        HoverFixture f(axis, axis * .25);
        const auto initial = f.local.host.snapshot();
        const auto first = f.prepare();
        require(first.status == MovementStatus::ready && first.preference.velocity == axis * .875,
                "correct the excess distance from a displaced moving body");
        f.local.tick(ExecutionEvent::began);
        f.advance(true);
        double error = (f.reference.position - f.local.host.snapshot().state.position).length();
        require(error == .71875, "observe the first correction instead of resampling the anchor");
        for (unsigned phase = 1; phase < 6; ++phase) {
            const bool retain = phase < 5;
            f.observeReference();
            const auto next = f.continuation(retain);
            require(next.preparation.status == MovementStatus::ready && next.proposal.command
                        && next.proposal.command->execution() == LocalFixture::grant,
                    "all correction phases run under one grant");
            f.local.settle(*next.proposal.command, ExecutionEvent::began);
            f.advance(retain);
            const auto observed = f.local.host.snapshot();
            const auto remaining = (f.reference.position - observed.state.position).length();
            require(remaining <= error && observed.time == (phase + 1) * .5
                        && (retain ? observed.owner == LocalFixture::grant : !observed.owner),
                    "the measured error decreases while receipts preserve the phase ownership");
            error = remaining;
        }
        const auto end = f.local.host.snapshot();
        require(error == .0791015625 && error < HoverFixture::radius
                    && end.state.position == initial.state.position + axis * .9208984375
                    && end.state.velocity == Vec3{} && !end.owner,
                "the observed body comes to rest inside the position band");
    }
}

void hoverFreshness() {
    HoverFixture f;
    require(f.prepare().status == MovementStatus::ready, "admit the first hover phase");
    f.local.tick(ExecutionEvent::began);
    f.advance(true);
    const auto before = f.local.host.snapshot();
    const auto commands = f.local.host.appliedCommands;
    const auto stale = f.continuation(true);
    const auto unchanged = f.local.host.snapshot();
    require(stale.preparation.status == MovementStatus::stale
                && stale.preparation.preference.status == SteeringStatus::staleTarget
                && !stale.proposal.command && unchanged.version == before.version
                && unchanged.state == before.state && unchanged.time == before.time
                && unchanged.owner == LocalFixture::grant
                && f.local.host.appliedCommands == commands,
            "the old point observation cannot publish another hover phase");
    const auto stop = f.local.stop();
    f.local.host.safetyTick(.125, f.local.physical);
    const auto receipt =
        f.local.host.reconcile(stop.execution(), stop.sequence(), f.local.physical);
    require(f.local.execution->acknowledge(receipt).event == ExecutionEvent::interrupted
                && !f.local.host.snapshot().owner && f.local.host.snapshot().state == before.state,
            "the already proved hold settles the stop through the original authority");
}

void hoverRefusals() {
    HoverFixture force({}, {}, {0, -10, 0}, 19);
    HoverFixture coverage({1, 0, 0});
    coverage.local.scene.domain = Aabb::fromCorners({-.25, 4.75, -.25}, {.25, 5.25, .25});
    for (const auto entry : {std::pair{&force, MovementRefusal::capability},
                             std::pair{&coverage, MovementRefusal::coverage}}) {
        auto& f = *entry.first;
        const auto before = f.local.host.snapshot();
        const auto built = f.prepare();
        const auto after = f.local.host.snapshot();
        require(built.status == MovementStatus::unsupported && built.refusal == entry.second
                    && !f.local.execution && f.local.host.appliedCommands == 0
                    && f.local.host.physicsSteps == 0 && before.state == after.state
                    && before.version == after.version && before.time == after.time && !after.owner,
                "hover refuses unavailable force or body coverage before physical effects");
    }
}

SteeringExecutionBuild prepareLocal(LocalFixture& f) {
    const auto sample = f.population();
    require(sample.population.has_value(), "sample the local neighborhood");
    const AvoidancePhaseInput input{*sample.population, 0, {}, nullptr, true, f.plane};
    return f.prepare(input);
}

LocalSetup leashSetup(bool ground, double radius) {
    LocalSetup setup;
    setup.anchorBoundary =
        MovementAnchorBoundary{{0, ground ? 0. : 5., 0}, radius, 8, LocalFixture::source};
    return setup;
}

void holdRadiusRecovery() {
    for (const bool ground : {true, false}) {
        LocalSetup setup;
        setup.range = SteeringRangeSettings{0, 0, .5, 1};
        LocalFixture f(ground, {}, 12, setup);
        const auto initial = f.host.snapshot();
        f.intent = {};
        f.intent.target.position = initial.state.position + Vec3{1, 0, 0};
        f.intent.radial = steeringAlgorithms::maintainBand;
        const auto built = prepareLocal(f);
        require(built.status == MovementStatus::ready
                    && built.preference.velocity == Vec3{.5, 0, 0},
                "the band can request recovery from outside its radius");
        f.tick(ExecutionEvent::began);
        for (unsigned step = 0; step < 4; ++step)
            f.tick(ExecutionEvent::advanced);
        const auto end = f.host.snapshot();
        require(
            end.state.position == initial.state.position + Vec3{.125, 0, 0}
                && (end.state.position - f.intent.target.position).length() > .5,
            "an admitted recovery phase makes progress while still outside the preference band");
    }
}

void leashContinuous() {
    Memory memory;
    const SourceRevision source{42, 1};
    MovementAnchorBoundary boundary{{}, .75, 4, source};
    const ForceMotion excursion{{}, {4, 0, 0}, {-8, 0, 0}, {}, 0};
    ForceTrajectory outward(excursion, 0, 1);
    WorkBudget work(1000);
    WorkContext context{work, memory};
    const auto exceeded = checkAnchorBoundary(boundary, source, outward, context);
    require(exceeded.status == MovementStatus::refused && exceeded.refusal == MovementRefusal::range
                && excursion.sample(0).position == Vec3{} && excursion.sample(1).position == Vec3{},
            "a mid-phase excursion is refused even when both endpoints coincide at the anchor");

    const ForceMotion corner{{0, 1, 0}, {2, 0, 0}, {-2, -2, 0}, {}, 0};
    ForceTrajectory curved(corner, 0, 1);
    boundary.radius = 1.25;
    boundary.maximumSubdivision = 0;
    const auto unresolved = checkAnchorBoundary(boundary, source, curved, context);
    require(unresolved.status == MovementStatus::unsupported
                && unresolved.refusal == MovementRefusal::coverage,
            "an outer box alone cannot certify the curved motion");
    boundary.maximumSubdivision = 4;
    const auto accepted = checkAnchorBoundary(boundary, source, curved, context);
    require(accepted.status == MovementStatus::ready && memory.peak > 0 && memory.live == 0,
            "bounded subdivision certifies the curved motion and releases its scratch");

    WorkBudget shortWork(3);
    WorkContext shortContext{shortWork, memory};
    require(checkAnchorBoundary(boundary, source, curved, shortContext).status
                    == MovementStatus::workLimit
                && shortWork.exhausted(),
            "the interval search respects the shared work grant");
    WorkContext noScratch{work, *std::pmr::null_memory_resource()};
    bool allocationRefused = false;
    try {
        (void)checkAnchorBoundary(boundary, source, curved, noScratch);
    } catch (const std::bad_alloc&) {
        allocationRefused = true;
    }
    require(allocationRefused, "an inconclusive interval requires caller-owned scratch");
    boundary = {{1, 2, 3}, 0, 0, source};
    const ForceMotion rest{boundary.center, {}, {}, {}, 0};
    ForceTrajectory hold(rest, 0, 0);
    require(checkAnchorBoundary(boundary, source, hold, context).status == MovementStatus::ready,
            "a literal zero-radius hold is valid at the translated anchor");
    require(checkAnchorBoundary(boundary, {source.identity, 2}, hold, context).status
                == MovementStatus::stale,
            "a different world revision cannot use the old anchor");
}

void leashInterruption() {
    for (const bool ground : {true, false}) {
        LocalFixture f(ground, {}, 12, leashSetup(ground, .75));
        f.firstPhase();
        const auto boundary = f.host.snapshot();
        require(std::abs(boundary.state.position.x - .375) < 1e-7,
                "the nominal phase is inside the radius");
        require(f.execution->requestInterruption().event == ExecutionEvent::interruptionRequested,
                "interrupt through the existing authority");
        const auto stop = f.stop();
        for (unsigned step = 0; step < 4 && f.host.snapshot().owner; ++step) {
            f.host.safetyTick(.125, f.physical);
            require(f.host.snapshot().state.position.x <= .75,
                    "every applied braking interval remains inside the radius");
        }
        const auto receipt = f.host.reconcile(stop.execution(), stop.sequence(), f.physical);
        const auto end = f.host.snapshot();
        require(f.execution->acknowledge(receipt).event == ExecutionEvent::interrupted
                    && std::abs(end.state.position.x - .65625) < 1e-7
                    && end.state.velocity == Vec3{} && std::abs(end.time - .875) < 1e-7
                    && !end.owner && bool(end.state.support) == ground,
                "the brake settles inside the radius before releasing its authority");
        std::printf("leash %s phase_x=%.9f stop_x=%.9f time=%.9f\n",
                    ground ? "ground" : "volume",
                    boundary.state.position.x,
                    end.state.position.x,
                    end.time);
    }
}

void leashRefusals() {
    for (const bool ground : {true, false}) {
        LocalFixture f(ground, {}, 12, leashSetup(ground, .5));
        const auto before = f.host.snapshot();
        const auto built = prepareLocal(f);
        require(built.status == MovementStatus::refused && !f.execution
                    && f.host.snapshot().state == before.state && f.host.appliedCommands == 0,
                "a nominal phase inside the radius is refused if its brake would leave it");

        auto setup = leashSetup(ground, .5);
        setup.anchorBoundary->center.x = 1;
        LocalFixture outside(ground, {}, 12, setup);
        const auto start = outside.host.snapshot();
        const auto rejected = prepareLocal(outside);
        require(rejected.status == MovementStatus::refused
                    && rejected.refusal == MovementRefusal::range && !outside.execution
                    && outside.host.snapshot().state == start.state
                    && outside.host.physicsSteps == 0,
                "the initial body position must already be within the hard boundary");

        LocalFixture actual(ground, {}, 12, leashSetup(ground, .75));
        const auto observed = actual.host.snapshot();
        require(prepareLocal(actual).status == MovementStatus::ready && actual.execution,
                "prepare a valid modeled phase before changing the actuation");
        const auto proposal = actual.execution->propose(observed, .125);
        require(proposal.command.has_value(), "obtain the begin command");
        actual.host.horizontalGain = 3;
        const auto receipt = actual.host.submit(*proposal.command, actual.physical);
        const auto untouched = actual.host.snapshot();
        require(receipt.status == ExecutionReceiptStatus::declined
                    && receipt.problem.movement == MovementStatus::refused
                    && receipt.problem.refusal == MovementRefusal::range
                    && untouched.state == observed.state && untouched.version == observed.version
                    && untouched.time == observed.time && !untouched.owner,
                "the actual force trace is checked independently at command admission");
    }
}

MovementObservation settleSpatialStop(LocalFixture& f) {
    if (!f.execution->report().interruptionRequested)
        require(f.execution->requestInterruption().event == ExecutionEvent::interruptionRequested,
                "request the retained force fallback");
    const auto stop = f.stop();
    for (unsigned step = 0; step < 8 && f.host.snapshot().owner; ++step)
        f.host.safetyTick(.125, f.physical);
    const auto receipt = f.host.reconcile(stop.execution(), stop.sequence(), f.physical);
    require(f.execution->acknowledge(receipt).event == ExecutionEvent::interrupted,
            "settle the spatial intent under the original authority");
    return f.host.snapshot();
}

void explorationMotion(bool confined) {
    for (const bool ground : {true, false}) {
        constexpr double radius = .82;
        LocalFixture f(ground, {}, 12, confined ? leashSetup(ground, radius) : LocalSetup{});
        const auto origin = f.host.snapshot().state.position;
        const auto normal = ground ? std::optional{Vec3{0, 1, 0}} : std::nullopt;
        SteeringExplorationSample sample{17, 0};
        constexpr SteeringWanderSettings wander{.75, .12};
        Vec3 heading{1, 0, 0};
        const unsigned completed = confined ? 2 : 4;
        const unsigned attempts = completed + (confined ? 1 : 0);
        for (unsigned phase = 0; phase < attempts; ++phase) {
            const auto before = f.host.snapshot();
            const auto steps = f.host.physicsSteps;
            const auto drawn = proposeSteeringWander(heading, normal, wander, sample, f.navigation);
            require(drawn.target.has_value(), "bounded exploratory direction");
            f.intent = {};
            f.intent.drive = SteeringDriveRequest{steeringAlgorithms::moveDirection,
                                                  *drawn.target,
                                                  {LocalFixture::frame, before.time}};
            if (phase == 0) {
                require(prepareLocal(f).status == MovementStatus::ready && f.execution,
                        "prepare the first exploratory phase");
                const auto begin = f.execution->propose(before, .125);
                require(begin.command.has_value(), "exploration begin command");
                const auto applied = f.host.submit(*begin.command, f.physical);
                require(applied.status == ExecutionReceiptStatus::applied, "host applies begin");
                const auto waiting = f.execution->acknowledge(
                    {applied.execution, applied.sequence, ExecutionReceiptStatus::unknown, {}, {}});
                WorkBudget replay(2);
                const auto same = proposeSteeringWander(heading, normal, wander, sample, replay);
                require(waiting.event == ExecutionEvent::awaitingReceipt && same.target
                            && same.target->direction == drawn.target->direction
                            && sample.offset == 0,
                        "unknown receipt preserves the caller's pending proposal");
                require(f.execution->acknowledge(applied).event == ExecutionEvent::began,
                        "same physical begin is confirmed");
            } else {
                const auto next = f.continuePhase(true);
                if (phase == completed) {
                    require(next.preparation.status == MovementStatus::refused
                                && !next.proposal.command && f.host.physicsSteps == steps
                                && f.host.snapshot().state == before.state
                                && next.proposal.update.report.phase
                                       == ExecutionPhase::needsInterruption
                                && next.proposal.update.report.authority
                                       == ExecutionAuthority::owned,
                            "confinement refuses continuation before effect");
                    break;
                }
                require(next.preparation.status == MovementStatus::ready && next.proposal.command
                            && next.proposal.command->execution() == LocalFixture::grant,
                        "continue exploration under the same authority");
                f.settle(*next.proposal.command, ExecutionEvent::began);
            }
            f.advancePhase(true);
            const auto after = f.host.snapshot();
            require((after.state.velocity - drawn.target->direction * wander.speed).length() < 1e-7
                        && f.host.physicsSteps > steps
                        && after.state.position != before.state.position
                        && after.owner == LocalFixture::grant && bool(after.state.support) == ground
                        && (!confined || (after.state.position - origin).length() < radius),
                    "observed body follows the admitted heading");
            sample.offset = drawn.nextOffset;
            heading = drawn.target->direction;
        }
        const auto end = settleSpatialStop(f);
        require(sample.offset == completed * (ground ? 1U : 2U) && end.state.velocity == Vec3{}
                    && !end.owner && (!confined || (end.state.position - origin).length() < radius),
                "draw count follows confirmed phases, and fallback ends at rest");
        std::printf("exploration %s %s words=%llu physics=%llu displacement=%.9f\n",
                    confined ? "roam" : "wander",
                    ground ? "ground" : "volume",
                    static_cast<unsigned long long>(sample.offset),
                    static_cast<unsigned long long>(f.host.physicsSteps),
                    (end.state.position - origin).length());
    }
}

void flockMotion() {
    for (const bool ground : {true, false}) {
        LocalFixture f(ground);
        const auto observed = f.host.snapshot();
        const auto snapshot = f.population();
        require(snapshot.population.has_value(), "fresh flock snapshot");
        const auto& population = *snapshot.population;
        const std::array<std::uint64_t, 2> groups{1, 1};
        const FlockMembership membership{population.source()->description().revision, groups};
        std::array<std::size_t, 1> scratch{};
        const FlockSettings settings{{8, 1}, {8, 2}, {8, 1}, 1, 1};
        const auto desired = evaluateFlock(population,
                                           0,
                                           observed,
                                           LocalFixture::frame,
                                           membership,
                                           settings,
                                           scratch,
                                           f.navigation);
        const Vec3 expected{.3125, 0, .03125};
        require(desired.preferences && desired.preferences->velocity
                    && (*desired.preferences->velocity - expected).length() < 1e-7,
                "all three group preferences contribute to the requested velocity");
        f.intent = {};
        f.intent.drive =
            SteeringDriveRequest{steeringAlgorithms::moveVelocity,
                                 SteeringVelocityTarget{*desired.preferences->velocity},
                                 {LocalFixture::frame, observed.time}};
        const AvoidancePhaseInput avoidance{population, 0, {}, nullptr, true, f.plane};
        const auto prepared = f.prepare(avoidance);
        require(prepared.status == MovementStatus::ready && prepared.avoidedVelocity && f.execution
                    && !f.host.snapshot().owner,
                "same population goes through avoidance and physical preparation");
        f.tick(ExecutionEvent::began);
        f.advancePhase(true);
        const auto after = f.host.snapshot();
        require(after.owner == LocalFixture::grant && bool(after.state.support) == ground
                    && (after.state.velocity - expected).length() < 1e-7
                    && after.state.position.x > observed.state.position.x
                    && after.state.position.z > observed.state.position.z,
                "host physically applies group preference");
        const auto end = settleSpatialStop(f);
        require(!end.owner && end.state.velocity == Vec3{},
                "observed group motion settles at rest");
        std::printf("flock %s work=%llu scratch=%zu physical_steps=%llu\n",
                    ground ? "ground" : "volume",
                    static_cast<unsigned long long>(desired.work),
                    sizeof(scratch),
                    static_cast<unsigned long long>(f.host.physicsSteps));
    }
}

void flockAdmission() {
    for (const bool ground : {true, false}) {
        LocalSetup setup;
        setup.peerDistance = .65;
        LocalFixture f(ground, {}, 12, setup);
        const auto observed = f.host.snapshot();
        const auto snapshot = f.population();
        require(snapshot.population.has_value(), "nonmember present in physical population");
        const auto& population = *snapshot.population;
        const auto revision = population.source()->description().revision;
        const std::array<std::uint64_t, 2> groups{1, 2};
        std::array<std::size_t, 1> scratch{};
        const FlockSettings settings{{2, 1}, {2, 1}, {2, 1}, 1, 1};
        const auto stale = evaluateFlock(population,
                                         0,
                                         observed,
                                         LocalFixture::frame,
                                         {{revision.identity, revision.revision + 1}, groups},
                                         settings,
                                         scratch,
                                         f.navigation);
        require(stale.status == NeighborStatus::stale && !stale.preferences,
                "stale group map publishes no movement preference");
        const auto neutral = evaluateFlock(population,
                                           0,
                                           observed,
                                           LocalFixture::frame,
                                           {revision, groups},
                                           settings,
                                           scratch,
                                           f.navigation);
        require(neutral.preferences && !neutral.preferences->velocity && neutral.candidates == 1,
                "other group contributes no preference");
        const AvoidancePhaseInput avoidance{population, 0, {}, nullptr, true, f.plane};
        const auto prepared = f.prepare(avoidance);
        require(prepared.status == MovementStatus::unsupported
                    && prepared.refusal == MovementRefusal::coverage && !f.execution
                    && f.host.physicsSteps == 0 && f.host.snapshot().state == observed.state,
                "nonmember's overlapping hull prevents a continuous separation proof");
    }
}

void formationMotion() {
    for (const bool ground : {true, false}) {
        constexpr double responseTime = 2.5;
        LocalSetup setup;
        setup.range = SteeringRangeSettings{0, 0, 0, responseTime};
        LocalFixture f(ground, {}, 12, setup);
        const std::array<std::size_t, 2> members{0, 1};
        const std::array oldSlots{FormationSlot{1, {.5, 0, 0}}, FormationSlot{}};
        const std::array newSlots{FormationSlot{2, {-1, 0, 0}}, FormationSlot{}};
        std::uint64_t targetWork{};
        for (unsigned phase = 0; phase < 3; ++phase) {
            const auto before = f.host.snapshot();
            const auto snapshot = f.population();
            require(snapshot.population.has_value(), "current formation population");
            const auto& population = *snapshot.population;
            const auto& source = *population.source();
            const auto revision = source.description().revision;
            const FormationEpoch current{{LocalFixture::frame, before.time},
                                         {139, phase == 2 ? 2U : 1U}};
            const SteeringFrameObservation frame{before.state.position
                                                     + Vec3{0, ground ? 0. : .2, .2},
                                                 {0, 0, 1},
                                                 {0, 1, 0},
                                                 {.125, 0, .125},
                                                 {0, .25, 0},
                                                 current.steering,
                                                 current.formation};
            const auto used = f.navigation.used();
            SteeringOffsetResult target{SteeringStatus::invalidInput, {}};
            if (phase == 0)
                target = resolveFormationCenter(
                    source, {current.formation, revision, members}, current, f.navigation);
            else if (phase == 1)
                target = resolveFormationSlot(
                    frame, oldSlots.front(), current.formation, current, f.navigation);
            else {
                const auto stale = resolveAssignedFormationSlot(
                    source, frame, {{139, 1}, revision, oldSlots}, 0, {1}, current, f.navigation);
                require(stale.status == SteeringStatus::staleTarget && !stale.target
                            && f.host.snapshot().state == before.state && !f.execution->pending(),
                        "old assignment cannot publish a new movement phase");
                target = resolveAssignedFormationSlot(source,
                                                      frame,
                                                      {current.formation, revision, newSlots},
                                                      0,
                                                      {1},
                                                      current,
                                                      f.navigation);
            }
            targetWork += f.navigation.used() - used;
            require(target.target && target.target->motion, "resolve current formation target");
            const auto expected =
                target.target->motion->velocity
                + (target.target->position - before.state.position) / responseTime;
            f.intent = {};
            f.intent.target = target.target->view();
            f.intent.radial = steeringAlgorithms::maintainRange;
            const AvoidancePhaseInput avoidance{population, 0, {}, nullptr, true, f.plane};
            if (phase == 0) {
                require(f.prepare(avoidance).status == MovementStatus::ready && f.execution,
                        "prepare the shared center under the physical owner");
                f.tick(ExecutionEvent::began);
            } else {
                const auto continuation =
                    f.builder.continueSteeringExecution(*f.execution,
                                                        f.world,
                                                        f.model,
                                                        f.registry,
                                                        f.intent,
                                                        before,
                                                        .5,
                                                        &avoidance,
                                                        f.world.boundaryPermit());
                require(continuation.preparation.status == MovementStatus::ready
                            && continuation.proposal.command
                            && continuation.proposal.command->execution() == LocalFixture::grant,
                        "continue with fixed and assigned slots under the same authority");
                f.settle(*continuation.proposal.command, ExecutionEvent::began);
            }
            f.intent = {};
            f.advancePhase(true);
            const auto after = f.host.snapshot();
            require(after.owner == LocalFixture::grant
                        && after.state.position != before.state.position
                        && bool(after.state.support) == ground
                        && (after.state.velocity - expected).length() < 1e-7,
                    "physical velocity follows the formation reference with position correction");
            if (phase == 2)
                require(after.state.velocity.z < 0,
                        "fresh assignment changes the observed direction");
        }
        const auto end = settleSpatialStop(f);
        require(!end.owner && end.state.velocity == Vec3{} && targetWork == 9,
                "formation phases and stop settled, with bounded target work");
        std::printf("formation %s target_work=%llu steps=%llu\n",
                    ground ? "ground" : "volume",
                    static_cast<unsigned long long>(targetWork),
                    static_cast<unsigned long long>(f.host.physicsSteps));
    }
}

void formationBlocked() {
    for (const bool ground : {true, false}) {
        LocalSetup setup;
        setup.range = SteeringRangeSettings{0, 0, 0, 1};
        LocalFixture f(ground, {}, 12, setup);
        const auto before = f.host.snapshot();
        const auto origin = before.state.position;
        f.scene.physics.obstacles = {
            *Aabb::fromCorners(origin + Vec3{.35, -.3, -.3}, origin + Vec3{.5, .3, .3})};
        const FormationEpoch epoch{{LocalFixture::frame, before.time}, {139, 1}};
        const SteeringFrameObservation frame{
            origin, {1, 0, 0}, {0, 1, 0}, {}, {}, epoch.steering, epoch.formation};
        const auto target =
            resolveFormationSlot(frame, {1, {2, 0, 0}}, epoch.formation, epoch, f.navigation);
        require(target.target.has_value(), "fixed slot remains a valid geometric target");
        f.intent = {};
        f.intent.target = target.target->view();
        f.intent.radial = steeringAlgorithms::maintainRange;
        const auto result = prepareLocal(f);
        require(result.status == MovementStatus::refused
                    && result.refusal == MovementRefusal::collision && !f.execution
                    && f.host.physicsSteps == 0 && f.host.snapshot().state == before.state,
                "obstacle rejects the proposed approach before any actuation");
    }
}

// One continuous test trajectory. The displacement promise covers both
// segments, and each segment publishes its own population identity.
class QueuePeer final : public ForceTraceGuard {
public:
    explicit QueuePeer(bool ground)
        : ForceTraceGuard(externalSettings().trace, 0, externalSettings().holdDuration),
          stopped_(shape_, segment(ground, false)), moving_(shape_, segment(ground, true)) {}
    bool observationsAvailable(double time) const noexcept override {
        return active(time).observationsAvailable(time);
    }
    std::optional<SourceRevision> boundsRevision() const noexcept override {
        return stopped_.boundsRevision();
    }

private:
    static LinearNeighborSettings segment(bool ground, bool moving) {
        auto settings = localNeighbor(ground, {}, moving ? 4.25 : 4.5);
        settings.velocity = moving ? Vec3{.5, 0, 0} : Vec3{};
        if (moving)
            ++settings.populationIdentity;
        return settings;
    }
    const LinearNeighbor& active(double time) const noexcept {
        return time < .5 ? stopped_ : moving_;
    }
    AvoidancePopulationBuild population(const MovementObservation& self,
                                        WorkContext& context) const override {
        return active(self.time).sample(self, context);
    }
    BodyBoxes shape_{Vec3{.2, .2, .2}};
    LinearNeighbor stopped_, moving_;
};

void queueMotion() {
    for (const bool ground : {true, false}) {
        QueuePeer peer(ground);
        LocalSetup setup;
        setup.velocity = {.5, 0, 0};
        setup.traceGuard = &peer;
        LocalFixture f(ground, {}, 12, setup);
        const std::array<std::size_t, 2> order{1, 0};
        constexpr SourceRevision revision{141, 1};
        const QueueSettings settings{4.125, .25, 2, 1.5, 4};
        std::uint64_t targetWork{};
        for (unsigned phase = 0; phase < 3; ++phase) {
            const auto before = f.host.snapshot();
            const auto sample = f.population();
            require(sample.population.has_value(), "same queue and avoidance snapshot");
            const auto& population = *sample.population;
            const auto& source = *population.source();
            const QueueObservation observed{
                before, 1, revision, {LocalFixture::frame, before.time}, {1, 0, 0}};
            const auto used = f.navigation.used();
            const auto chosen = evaluateQueue(source,
                                              {revision, source.description().revision, order},
                                              observed,
                                              settings,
                                              f.navigation);
            targetWork += f.navigation.used() - used;
            require(chosen.preference && chosen.preference->predecessor.value == 2
                        && (phase < 2 ? chosen.preference->terminalSpeedLimit == 0
                                      : chosen.preference->terminalSpeedLimit > 0),
                    "stop before moving again when the observed gap opens");
            f.intent = {};
            f.intent.drive = chosen.preference->drive;
            f.intent.terminalSpeedLimit = chosen.preference->terminalSpeedLimit;
            const AvoidancePhaseInput avoidance{population, 0, {}, nullptr, true, f.plane};
            if (phase == 0) {
                require(f.prepare(avoidance).status == MovementStatus::ready && f.execution,
                        "admit the queue's initial braking phase");
                f.tick(ExecutionEvent::began);
            } else {
                const auto continuation =
                    f.builder.continueSteeringExecution(*f.execution,
                                                        f.world,
                                                        f.model,
                                                        f.registry,
                                                        f.intent,
                                                        before,
                                                        .5,
                                                        &avoidance,
                                                        f.world.boundaryPermit());
                require(continuation.preparation.status == MovementStatus::ready
                            && continuation.proposal.command
                            && continuation.proposal.command->execution() == LocalFixture::grant,
                        "queue holds and restarts under the same authority");
                f.settle(*continuation.proposal.command, ExecutionEvent::began);
            }
            f.advancePhase(true);
            const auto after = f.host.snapshot();
            require(bool(after.state.support) == ground && after.owner == LocalFixture::grant
                        && (phase < 2 ? after.state.velocity == Vec3{}
                                      : after.state.velocity.x > 0
                                            && after.state.position.x > before.state.position.x),
                    "physical observation confirms braking, waiting and restart");
        }
        const auto end = settleSpatialStop(f);
        require(!end.owner && end.state.velocity == Vec3{} && targetWork == 6,
                "same authority settles the queue's stop");
        std::printf("queue %s target_work=%llu steps=%llu\n",
                    ground ? "ground" : "volume",
                    static_cast<unsigned long long>(targetWork),
                    static_cast<unsigned long long>(f.host.physicsSteps));
    }
}

void queueBlocked() {
    for (const bool ground : {true, false}) {
        LocalFixture f(ground);
        const auto before = f.host.snapshot();
        const auto origin = before.state.position;
        f.scene.physics.obstacles = {
            *Aabb::fromCorners(origin + Vec3{.35, -.3, -.3}, origin + Vec3{.5, .3, .3})};
        const auto sample = f.population();
        require(sample.population.has_value(), "queue obstruction fixture");
        const auto& population = *sample.population;
        const auto& source = *population.source();
        const std::array<std::size_t, 2> order{1, 0};
        const QueueOrder queue{{141, 1}, source.description().revision, order};
        QueueObservation observed{
            before, 1, {141, 2}, {LocalFixture::frame, before.time}, {1, 0, 0}};
        const QueueSettings settings{1, .25, 2, 1.5, 4};
        const auto stale = evaluateQueue(source, queue, observed, settings, f.navigation);
        require(stale.status == SteeringStatus::staleTarget && !stale.preference,
                "stale order cannot prepare a physical phase");
        observed.order = queue.revision;
        const auto chosen = evaluateQueue(source, queue, observed, settings, f.navigation);
        require(chosen.preference.has_value(),
                "valid queue preference is independent of obstacles");
        f.intent = {};
        f.intent.drive = chosen.preference->drive;
        f.intent.terminalSpeedLimit = chosen.preference->terminalSpeedLimit;
        const AvoidancePhaseInput avoidance{population, 0, {}, nullptr, true, f.plane};
        const auto result = f.prepare(avoidance);
        require(result.status == MovementStatus::refused
                    && result.refusal == MovementRefusal::collision && !f.execution
                    && f.host.physicsSteps == 0 && f.host.snapshot().state == before.state,
                "the obstacle rejects the queue approach before actuation");
    }
}

void yieldingMotion() {
    for (const bool ground : {true, false}) {
        const double y = ground ? 0 : 5;
        const BodyBoxes shape(Vec3{.2, .2, .2});
        auto peerSettings = localNeighbor(ground, {}, 5.5);
        peerSettings.velocity = {0, 0, 1.5};
        peerSettings.population.maximumActorRadius = .5;
        const LinearNeighbor peer(shape, peerSettings);
        LocalSetup setup;
        setup.traceGuard = &peer;
        LocalFixture f(ground, {}, 12, setup);
        constexpr SourceRevision interaction{143, 1};
        const auto conflict = *Aabb::fromCorners({5.25, y - .25, -.25}, {5.75, y + .25, .25});
        const std::array expected{YieldAction::approach,
                                  YieldAction::giveWay,
                                  YieldAction::hold,
                                  YieldAction::hold,
                                  YieldAction::resume};
        std::optional<ExecutionReceipt> late;
        std::uint64_t targetWork{};
        for (std::size_t phase = 0; phase < expected.size(); ++phase) {
            const auto before = f.host.snapshot();
            const auto snapshot = f.population();
            require(snapshot.population.has_value(), "same yielding and avoidance population");
            const auto& population = *snapshot.population;
            YieldDirective directive{interaction,
                                     population.source()->description().revision,
                                     {1},
                                     {2},
                                     conflict,
                                     YieldMode::untilClear,
                                     phase >= 2,
                                     {}};
            if (phase == 0) {
                directive.mode = YieldMode::approach;
                directive.waitingPoint = Vec3{.3, y, 0};
            } else if (phase < 3) {
                directive.mode = YieldMode::giveWay;
                directive.waitingPoint = Vec3{.15, y, -.35};
            }
            const auto used = f.navigation.used();
            const auto decision =
                evaluateYield(population,
                              directive,
                              {before, 0, interaction, {LocalFixture::frame, before.time}},
                              {.26, .5},
                              f.navigation);
            targetWork += f.navigation.used() - used;
            require(decision.preference && decision.preference->action == expected[phase]
                        && (phase == 2 || phase == 3 ? decision.preference->possibleBlockers == 1
                                                     : decision.preference->possibleBlockers == 0),
                    "approach, give way and wait until the moving peer clears the zone");
            if (decision.preference->steering)
                f.intent = *decision.preference->steering;
            else {
                f.intent = {};
                f.intent.drive = SteeringDriveRequest{steeringAlgorithms::moveVelocity,
                                                      SteeringVelocityTarget{{.6, 0, 0}},
                                                      {LocalFixture::frame, before.time}};
            }
            const AvoidancePhaseInput avoidance{population, 0, {}, nullptr, true, f.plane};
            if (phase == 0) {
                require(f.prepare(avoidance).status == MovementStatus::ready && f.execution,
                        "admit the yield approach under the existing owner");
                f.tick(ExecutionEvent::began);
            } else {
                const auto continueUnderOwner = [&] {
                    return f.builder.continueSteeringExecution(*f.execution,
                                                               f.world,
                                                               f.model,
                                                               f.registry,
                                                               f.intent,
                                                               before,
                                                               .5,
                                                               &avoidance,
                                                               f.world.boundaryPermit());
                };
                if (late) {
                    const auto pending = continueUnderOwner();
                    require(!pending.proposal.command
                                && pending.proposal.update.event == ExecutionEvent::awaitingReceipt
                                && f.execution->acknowledge(*late).event
                                       == ExecutionEvent::advanced,
                            "a clear crossing cannot replace an unresolved wait command");
                    late.reset();
                }
                const auto next = continueUnderOwner();
                require(next.preparation.status == MovementStatus::ready && next.proposal.command
                            && next.proposal.command->execution() == LocalFixture::grant,
                        "publish the next yield phase under the same authority");
                f.settle(*next.proposal.command, ExecutionEvent::began);
            }
            if (phase == 3) {
                for (unsigned step = 0; step < 3; ++step)
                    f.tick(ExecutionEvent::advanced);
                const auto last = f.execution->propose(f.host.snapshot(), .125);
                require(last.command.has_value(), "last waiting interval");
                late = f.host.submit(*last.command, f.physical);
                require(late->status == ExecutionReceiptStatus::applied
                            && f.execution
                                       ->acknowledge({late->execution,
                                                      late->sequence,
                                                      ExecutionReceiptStatus::unknown,
                                                      {},
                                                      {}})
                                       .event
                                   == ExecutionEvent::awaitingReceipt,
                        "actual final waiting step has an unresolved receipt");
            } else
                f.advancePhase(true);
            const auto after = f.host.snapshot();
            const bool movedAsExpected =
                phase == 0 || phase == 4 ? after.state.position.x > before.state.position.x
                : phase == 1             ? after.state.position.z < before.state.position.z
                                         : after.state.velocity == Vec3{};
            if (!movedAsExpected)
                std::fprintf(stderr,
                             "yield %s phase=%zu dx=%.17g dz=%.17g speed=%.17g\n",
                             ground ? "ground" : "volume",
                             phase,
                             after.state.position.x - before.state.position.x,
                             after.state.position.z - before.state.position.z,
                             after.state.velocity.length());
            require(after.owner == LocalFixture::grant && bool(after.state.support) == ground
                        && movedAsExpected,
                    "physical receipts observe the approach, refuge, waiting and renewed motion");
        }
        const auto end = settleSpatialStop(f);
        require(!late && !end.owner && end.state.velocity == Vec3{},
                "release after the final brake");
        std::printf("yield %s target_work=%llu steps=%llu\n",
                    ground ? "ground" : "volume",
                    static_cast<unsigned long long>(targetWork),
                    static_cast<unsigned long long>(f.host.physicsSteps));
    }
}

void yieldingBlocked() {
    for (const bool ground : {true, false}) {
        LocalFixture f(ground);
        const auto before = f.host.snapshot();
        const auto origin = before.state.position;
        f.scene.physics.obstacles = {
            *Aabb::fromCorners(origin + Vec3{.35, -.3, -.3}, origin + Vec3{.5, .3, .3})};
        const auto snapshot = f.population();
        require(snapshot.population.has_value(), "yield refuge obstruction fixture");
        const auto& population = *snapshot.population;
        const YieldDirective directive{
            {143, 1},
            population.source()->description().revision,
            {1},
            {2},
            *Aabb::fromCorners(origin + Vec3{4, -.25, -.25}, origin + Vec3{4.5, .25, .25}),
            YieldMode::giveWay,
            false,
            origin + Vec3{2, 0, 0}};
        const auto refuge =
            evaluateYield(population,
                          directive,
                          {before, 0, directive.interaction, {LocalFixture::frame, before.time}},
                          {.125, .5},
                          f.navigation);
        require(refuge.preference && refuge.preference->steering,
                "refuge geometry is a preference");
        f.intent = *refuge.preference->steering;
        const AvoidancePhaseInput avoidance{population, 0, {}, nullptr, true, f.plane};
        const auto result = f.prepare(avoidance);
        require(result.status == MovementStatus::refused
                    && result.refusal == MovementRefusal::collision && !f.execution
                    && f.host.physicsSteps == 0 && f.host.snapshot().state == before.state,
                "blocked refuge is rejected before movement");
    }
}

void avoidPoint() {
    for (const bool ground : {true, false}) {
        for (const double offset : {0., .5, 1.}) {
            LocalSetup setup;
            setup.flee = FleeSettings{1};
            LocalFixture f(ground, {}, 12, setup);
            const auto initial = f.host.snapshot();
            const Vec3 point = initial.state.position + Vec3{offset, 0, 0};
            const SteeringTargetObservation reference{
                point,
                SteeringTargetMotion{{},
                                     LocalFixture::frame,
                                     {130, 1},
                                     initial.time,
                                     initial.time,
                                     SteeringTargetTimeModel::instantaneous}};
            f.intent = {};
            f.intent.target = reference.view();
            f.intent.linear = steeringAlgorithms::flee;
            const auto built = prepareLocal(f);
            const auto preferred = offset == .5 ? Vec3{-1.5, 0, 0} : Vec3{};
            require(built.status == MovementStatus::ready && built.preference.velocity == preferred
                        && f.execution && !f.host.snapshot().owner,
                    "flee selects a direction only inside the configured distance from the point");
            f.tick(ExecutionEvent::began);
            f.advancePhase(true);
            const auto after = f.host.snapshot();
            require((offset == .5 ? after.state.position.x < -.37 : after.state == initial.state)
                        && after.owner == LocalFixture::grant,
                    "the observed body moves away or stays at rest without an invented direction");
            const auto end = settleSpatialStop(f);
            require((offset == .5 ? (end.state.position - point).length() > 1
                                  : end.state == initial.state)
                        && end.state.velocity == Vec3{} && !end.owner,
                    "finish the physical fallback at rest");
        }
    }
}

SteeringRegionResult selectExit(LocalFixture& f,
                                std::span<const Vec3> exits,
                                PointRelation relation = PointRelation::outside) {
    const auto observed = f.host.snapshot();
    const SteeringEpoch epoch{LocalFixture::frame, observed.time};
    return resolveSteeringRegion({observed.state.position, relation, exits, epoch, {131, 1}},
                                 observed.state.position,
                                 epoch,
                                 f.navigation);
}

std::optional<Aabb> observedBodyBox(const LocalFixture& f) {
    const auto position = f.host.snapshot().state.position;
    const auto point = Aabb::fromCorners(position, position);
    return point ? outerBodyBox(*point, f.scene.physics.shape.envelope()) : std::nullopt;
}

SidePreferenceResult
physicalSide(LocalFixture& f, SteeringSide side, Vec3 origin, const Aabb& obstacle, bool passing) {
    const auto observed = f.host.snapshot();
    const SideGuideEpoch epoch{{LocalFixture::frame, observed.time}, {147, 1}};
    const SteeringFrameObservation frame{
        origin, {1, 0, 0}, {0, 1, 0}, {}, {}, epoch.steering, epoch.guide};
    const SideGuide guide{frame, -1.5, 1.5};
    if (!passing)
        return resolveKeepSide(guide, epoch, side, .6, f.navigation);
    const auto body = observedBodyBox(f);
    require(body.has_value(), "observed shape supplies the lateral extent");
    const PassingSample sample{observed, *body, obstacle, epoch.steering};
    return resolvePassingSide(guide, epoch, side, observed, sample, {.6, .25}, f.navigation);
}

void sideMotion() {
    for (const bool ground : {true, false}) {
        for (const auto side : {SteeringSide::left, SteeringSide::right}) {
            LocalSetup setup;
            setup.plane = SteeringPlaneSettings{.5};
            setup.peerDistance = 8;
            LocalFixture f(ground, {}, 12, setup);
            const auto origin = f.host.snapshot().state.position;
            const auto obstacle =
                *Aabb::fromCorners(origin + Vec3{1, -.5, -.15}, origin + Vec3{1.25, .5, .15});
            f.scene.physics.obstacles = {obstacle};
            std::uint64_t targetWork{};
            for (unsigned phase = 0; phase < 6; ++phase) {
                const auto before = f.host.snapshot();
                const auto used = f.navigation.used();
                const auto chosen = physicalSide(f, side, origin, obstacle, phase < 5);
                targetWork += f.navigation.used() - used;
                require(chosen.normal.has_value(),
                        "passing and keep-side preferences are available");
                f.intent = {};
                f.intent.drive =
                    SteeringDriveRequest{steeringAlgorithms::moveVelocity,
                                         SteeringVelocityTarget{{.7, ground ? 0. : .125, 0}},
                                         {LocalFixture::frame, before.time}};
                f.intent.normal = chosen.normal;
                if (phase == 0) {
                    const auto first = prepareLocal(f);
                    if (first.status != MovementStatus::ready)
                        std::fprintf(stderr,
                                     "side approach status=%d refusal=%d preference=%d\n",
                                     int(first.status),
                                     int(first.refusal),
                                     int(first.preference.status));
                    require(first.status == MovementStatus::ready && f.execution,
                            "admit the lateral approach");
                    f.tick(ExecutionEvent::began);
                } else {
                    const auto next = f.continuePhase(true);
                    if (next.preparation.status != MovementStatus::ready)
                        std::fprintf(stderr,
                                     "side phase=%u status=%d refusal=%d\n",
                                     phase,
                                     int(next.preparation.status),
                                     int(next.preparation.refusal));
                    require(next.preparation.status == MovementStatus::ready
                                && next.proposal.command
                                && next.proposal.command->execution() == LocalFixture::grant,
                            "admit the next side correction under the same authority");
                    f.settle(*next.proposal.command, ExecutionEvent::began);
                }
                for (unsigned step = 0; step < 4; ++step) {
                    f.tick(ExecutionEvent::advanced);
                    const auto body = observedBodyBox(f);
                    require(body && !body->overlaps(obstacle), "physical body clears the obstacle");
                }
                const auto after = f.host.snapshot();
                require(after.state.position.x > before.state.position.x
                            && (side == SteeringSide::left ? after.state.position.z < origin.z
                                                           : after.state.position.z > origin.z)
                            && bool(after.state.support) == ground,
                        "observed travel follows the chosen side without losing forward progress");
                if (phase == 4) {
                    const auto body = observedBodyBox(f);
                    require(body && body->minimum().x > obstacle.maximum().x,
                            "the whole body passes the obstacle before keep-side takes over");
                }
            }
            const auto end = settleSpatialStop(f);
            require(!end.owner && end.state.velocity == Vec3{} && targetWork == 11
                        && (ground || end.state.position.y > origin.y),
                    "keep-side preserves volume climb and settles through the owner");
            std::printf("side %s %s target_work=%llu steps=%llu\n",
                        ground ? "ground" : "volume",
                        side == SteeringSide::left ? "left" : "right",
                        static_cast<unsigned long long>(targetWork),
                        static_cast<unsigned long long>(f.host.physicsSteps));
        }
    }
}

void sideBlocked() {
    for (const bool ground : {true, false}) {
        LocalSetup setup;
        setup.plane = SteeringPlaneSettings{.5};
        LocalFixture f(ground, {}, 12, setup);
        const auto before = f.host.snapshot();
        const auto origin = before.state.position;
        const auto obstacle =
            *Aabb::fromCorners(origin + Vec3{1, -.5, -.15}, origin + Vec3{1.25, .5, .15});
        const auto wall =
            *Aabb::fromCorners(origin + Vec3{-.5, -.5, -.5}, origin + Vec3{.5, .5, -.35});
        f.scene.physics.obstacles = {obstacle, wall};
        const auto chosen = physicalSide(f, SteeringSide::left, origin, obstacle, true);
        require(chosen.normal && chosen.normal->target.signedDistance > 0,
                "the requested left preference retains its sign");
        f.intent = {};
        f.intent.drive = SteeringDriveRequest{steeringAlgorithms::moveVelocity,
                                              SteeringVelocityTarget{{.7, 0, 0}},
                                              {LocalFixture::frame, before.time}};
        f.intent.normal = chosen.normal;
        const auto result = prepareLocal(f);
        if (result.refusal != MovementRefusal::collision)
            std::fprintf(stderr,
                         "side blocked status=%d refusal=%d preference=%d\n",
                         int(result.status),
                         int(result.refusal),
                         int(result.preference.status));
        require(result.status == MovementStatus::refused
                    && result.refusal == MovementRefusal::collision && !f.execution
                    && f.host.physicsSteps == 0 && f.host.snapshot().state == before.state,
                "blocked side is refused before movement");
    }
}

bool bodyInsideSection(const LocalFixture& f, const Aabb& bounds) {
    const auto body = observedBodyBox(f);
    return body && bounds.classify(body->minimum()) == PointRelation::inside
           && bounds.classify(body->maximum()) == PointRelation::inside;
}

void advanceSection(LocalFixture& f, const SteeringSectionResult& section, const Aabb& bounds) {
    require(section.preference.has_value(), "resolve a current section");
    f.intent = section.preference->composition();
    if (!f.execution) {
        const auto built = prepareLocal(f);
        if (built.status != MovementStatus::ready)
            std::fprintf(stderr,
                         "section first status=%d refusal=%d preference=%d\n",
                         int(built.status),
                         int(built.refusal),
                         int(built.preference.status));
        require(built.status == MovementStatus::ready && f.execution,
                "admit the first section with avoidance");
        f.tick(ExecutionEvent::began);
    } else {
        const auto next = f.continuePhase(true);
        if (next.preparation.status != MovementStatus::ready)
            std::fprintf(stderr,
                         "section continuation status=%d refusal=%d preference=%d\n",
                         int(next.preparation.status),
                         int(next.preparation.refusal),
                         int(next.preparation.preference.status));
        require(next.preparation.status == MovementStatus::ready && next.proposal.command
                    && next.proposal.command->execution() == LocalFixture::grant,
                "admit the section under the original authority");
        f.settle(*next.proposal.command, ExecutionEvent::began);
    }
    f.intent = {};
    for (unsigned step = 0; step < 4; ++step) {
        f.tick(ExecutionEvent::advanced);
        require(bodyInsideSection(f, bounds), "the observed whole body remains in the section");
    }
}

void laneMotion() {
    for (const bool ground : {true, false}) {
        LocalSetup setup;
        setup.plane = SteeringPlaneSettings{.75};
        LocalFixture f(ground, {}, 12, setup);
        const auto origin = f.host.snapshot().state.position;
        f.scene.domain =
            Aabb::fromCorners(origin + Vec3{-.5, -1, -.5}, origin + Vec3{3.5, 2, 1.25});
        std::uint64_t guideWork{};
        for (unsigned phase = 0; phase < 3; ++phase) {
            const auto before = f.host.snapshot();
            const SteeringGuideEpoch epoch{{LocalFixture::frame, before.time}, {148, 1}};
            const SteeringFrameObservation frame{origin + Vec3{0, 0, .5},
                                                 {1, ground ? 0. : .25, 0},
                                                 {0, 1, 0},
                                                 {},
                                                 {},
                                                 epoch.steering,
                                                 epoch.guide};
            const SteeringLaneSection lane{{frame, -1, 1}, 4};
            const auto used = f.navigation.used();
            const auto result =
                phase == 0
                    ? followSteeringLane(lane, epoch, before.state.position, 1, f.navigation)
                    : centerSteeringLane(lane, epoch, before.state.position, 1, f.navigation);
            guideWork += f.navigation.used() - used;
            advanceSection(f, result, *f.scene.domain);
            const auto after = f.host.snapshot();
            require(after.state.position.x > before.state.position.x
                        && (ground || after.state.position.y > before.state.position.y)
                        && (phase == 0 ? after.state.position.z == origin.z
                                       : after.state.position.z > before.state.position.z)
                        && after.owner == LocalFixture::grant
                        && bool(after.state.support) == ground,
                    "the lane advances and later centers without losing its tangent or contacts");
        }
        const auto end = settleSpatialStop(f);
        require(!end.owner && end.state.velocity == Vec3{} && bodyInsideSection(f, *f.scene.domain)
                    && guideWork == 3,
                "the lane fallback settles inside the same section");
        std::printf("lane %s guide_work=%llu steps=%llu\n",
                    ground ? "ground" : "volume",
                    static_cast<unsigned long long>(guideWork),
                    static_cast<unsigned long long>(f.host.physicsSteps));
    }
}

void corridorHandoff() {
    for (const bool ground : {true, false}) {
        LocalFixture f(ground);
        const auto origin = f.host.snapshot().state.position;
        const std::array bounds{
            *Aabb::fromCorners(origin + Vec3{-.6, -1, -.65}, origin + Vec3{1.6, 1.25, .65}),
            *Aabb::fromCorners(origin + Vec3{.125, -1, -.65}, origin + Vec3{1.6, 1.25, 2.25})};
        // Both phases and their fallbacks use the same physical L-shaped
        // corridor. Switching the guide does not change its revision.
        f.scene.domain = bounds.front().merged(bounds.back());
        f.scene.physics.obstacles = {
            *Aabb::fromCorners(origin + Vec3{-.6, -1, .65}, origin + Vec3{.125, 1.25, 2.25})};
        const std::array goals{origin + Vec3{1.05, 0, 0},
                               origin + Vec3{1.05, ground ? 0. : .5, 1.65}};
        std::uint64_t guideWork{};
        for (std::size_t index = 0; index < bounds.size(); ++index) {
            const auto before = f.host.snapshot();
            const SteeringGuideEpoch epoch{{LocalFixture::frame, before.time}, {149, index + 1}};
            require(bodyInsideSection(f, bounds[index]) && bodyInsideSection(f, bounds.front()),
                    "enter the next section from the body overlap");
            const SteeringCorridorSection section{
                bounds[index], goals[index], epoch.steering, epoch.guide};
            const auto used = f.navigation.used();
            const auto result =
                followSteeringCorridor(section, epoch, before.state.position, 1, f.navigation);
            guideWork += f.navigation.used() - used;
            advanceSection(f, result, bounds[index]);
            const auto after = f.host.snapshot();
            require(after.owner == LocalFixture::grant && bool(after.state.support) == ground
                        && (index == 0 ? after.state.position.x > origin.x
                                       : after.state.position.z > before.state.position.z
                                             && (ground || after.state.position.y > origin.y)),
                    "the observed body takes the bend toward the host point in the next section");
        }
        const auto end = settleSpatialStop(f);
        require(!end.owner && end.state.velocity == Vec3{} && bodyInsideSection(f, bounds.back())
                    && !bodyInsideSection(f, bounds.front()) && guideWork == 2,
                "the corridor fallback remains in the admitted section and releases the owner");
        std::printf("corridor %s guide_work=%llu steps=%llu\n",
                    ground ? "ground" : "volume",
                    static_cast<unsigned long long>(guideWork),
                    static_cast<unsigned long long>(f.host.physicsSteps));
    }
}

void corridorBlocked() {
    for (const bool ground : {true, false}) {
        for (const bool narrow : {false, true}) {
            LocalFixture f(ground);
            const auto before = f.host.snapshot();
            const auto origin = before.state.position;
            const SteeringGuideEpoch epoch{{LocalFixture::frame, before.time}, {149, 1}};
            const auto bounds = *Aabb::fromCorners(origin + Vec3{-.5, -1, narrow ? -.1 : -.5},
                                                   origin + Vec3{2, 1, narrow ? .1 : .5});
            f.scene.domain = bounds;
            if (!narrow)
                f.scene.physics.obstacles = {
                    *Aabb::fromCorners(origin + Vec3{.3, -.5, -.5}, origin + Vec3{.5, .5, .5})};
            const auto result = followSteeringCorridor(
                {bounds, origin + Vec3{1, 0, 0}, epoch.steering, epoch.guide},
                epoch,
                origin,
                1,
                f.navigation);
            require(result.preference.has_value(), "point guidance alone is available");
            f.intent = result.preference->composition();
            const auto built = prepareLocal(f);
            const auto reason = narrow ? MovementRefusal::coverage : MovementRefusal::collision;
            require(built.refusal == reason && !f.execution && f.host.physicsSteps == 0
                        && f.host.appliedCommands == 0 && f.host.snapshot().state == before.state,
                    "no command when the full body cannot fit or the corridor is obstructed");
        }
    }
}

TrafficObservation trafficObservation(const MovementObservation& observed,
                                      const AvoidancePopulation& population) {
    return {observed,
            0,
            population.source()->description().revision,
            {{LocalFixture::frame, observed.time}, {152, 1}}};
}

SteeringFrameObservation trafficFrame(Vec3 origin, SteeringGuideEpoch epoch) {
    return {origin, {1, 0, 0}, {0, 1, 0}, {}, {}, epoch.steering, epoch.guide};
}

void advanceTraffic(LocalFixture& f,
                    const AvoidancePopulation& population,
                    const TrafficPreference& preference,
                    const MovementObservation& before) {
    f.intent = preference.composition();
    const AvoidancePhaseInput avoidance{population, 0, {}, nullptr, true, f.plane};
    if (!f.execution) {
        const auto built = f.prepare(avoidance);
        if (built.status != MovementStatus::ready)
            std::fprintf(stderr,
                         "traffic first stage=%d status=%d refusal=%d\n",
                         int(preference.stage),
                         int(built.status),
                         int(built.refusal));
        require(built.status == MovementStatus::ready && f.execution, "admit traffic phase");
        f.tick(ExecutionEvent::began);
    } else {
        const auto next = f.builder.continueSteeringExecution(*f.execution,
                                                              f.world,
                                                              f.model,
                                                              f.registry,
                                                              f.intent,
                                                              before,
                                                              .5,
                                                              &avoidance,
                                                              f.world.boundaryPermit());
        if (next.preparation.status != MovementStatus::ready)
            std::fprintf(stderr,
                         "traffic continuation stage=%d status=%d refusal=%d\n",
                         int(preference.stage),
                         int(next.preparation.status),
                         int(next.preparation.refusal));
        require(next.preparation.status == MovementStatus::ready && next.proposal.command
                    && next.proposal.command->execution() == LocalFixture::grant,
                "continue under the same receipt owner");
        f.settle(*next.proposal.command, ExecutionEvent::began);
    }
    f.advancePhase(true);
}

void overtakingMotion() {
    for (const bool ground : {true, false}) {
        const BodyBoxes shape(Vec3{.2, .2, .2});
        auto config = localNeighbor(ground, {}, 3.25);
        config.velocity = {.2, 0, 0};
        config.population.maximumActorSpeed = 1.5;
        config.population.horizon = 1.25;
        const LinearNeighbor stream(shape, config);
        LocalSetup setup;
        setup.plane = SteeringPlaneSettings{.5};
        setup.traceGuard = &stream;
        LocalFixture f(ground, {}, 12, setup);
        const auto origin = f.host.snapshot().state.position;
        const OvertakeSettings settings{1.5, .2, 2.4, {2.75, .2}};
        const auto side = ground ? SteeringSide::left : SteeringSide::right;
        bool shifted{}, passed{}, returned{};
        std::uint64_t work{};
        for (unsigned phase = 0; phase < 24; ++phase) {
            const auto before = f.host.snapshot();
            const auto snapshot = f.population();
            require(snapshot.population.has_value(), "overtake uses the physical actor snapshot");
            const auto& population = *snapshot.population;
            const auto observed = trafficObservation(before, population);
            const auto frame = trafficFrame(origin, observed.guide);
            const auto used = f.navigation.used();
            const auto choice = evaluateOvertake(
                population, {frame, -3.25, 3.25}, observed, 1, side, settings, f.navigation);
            work += f.navigation.used() - used;
            require(choice.preference.has_value(), "overtaking preference is available");
            const auto stage = choice.preference->stage;
            if (stage == TrafficStage::shiftToPass) {
                require(!passed && !returned, "shift before passing");
                shifted = true;
            } else if (stage == TrafficStage::pass) {
                require(shifted && !returned, "pass only after lateral clearance");
                passed = true;
            } else {
                const auto& peer = population.source()->observations()[1].envelope;
                const auto body = observedBodyBox(f);
                require(stage == TrafficStage::returnToLane && passed && body
                            && body->minimum().x - peer.maximum().x >= settings.returnGap,
                        "return after the complete body passes the moving peer");
                returned = true;
            }
            advanceTraffic(f, population, *choice.preference, before);
            const auto after = f.host.snapshot();
            require(after.owner == LocalFixture::grant && bool(after.state.support) == ground,
                    "overtaking keeps its owner and contact model");
            if (returned && std::abs(after.state.position.z - origin.z) < .25)
                break;
        }
        const auto end = settleSpatialStop(f);
        const auto peer = stream.observe(end.time);
        require(shifted && passed && returned && !end.owner && end.state.velocity == Vec3{}
                    && std::abs(end.state.position.z - origin.z) < .25 && peer
                    && end.state.position.x > peer->state.position.x + settings.returnGap,
                "the agent returns to the original lane and settles at rest ahead");
        std::printf("overtake %s guide_work=%llu steps=%llu\n",
                    ground ? "ground" : "volume",
                    static_cast<unsigned long long>(work),
                    static_cast<unsigned long long>(f.host.physicsSteps));
    }
}

void mergingMotion(bool blocked) {
    for (const bool ground : {true, false}) {
        const double y = ground ? 0 : 5;
        const BodyBoxes shape(Vec3{.2, .2, .2});
        auto config = localNeighbor(ground, {}, 3.25);
        config.initial.z = -1;
        config.velocity = {.5, 0, 0};
        config.population.maximumActorSpeed = 1.5;
        config.population.horizon = 1.25;
        config.neighbors.maximumActors = 3;
        config.trace.maximumNeighbors = 2;
        const std::array rear{LinearActor{{3}, {-3.25, y, -1}, {.5, 0, 0}, shape}};
        const LinearNeighbor stream(shape, config, rear);
        LocalSetup setup;
        setup.plane = SteeringPlaneSettings{.85};
        setup.traceGuard = &stream;
        setup.maximumNeighbors = 2;
        if (blocked)
            setup.velocity = config.velocity;
        LocalFixture f(ground, {}, 12, setup);
        const auto origin = f.host.snapshot().state.position;
        if (blocked)
            f.scene.physics.obstacles = {
                *Aabb::fromCorners(origin + Vec3{-.5, -.5, -.6}, origin + Vec3{1, .5, -.28})};
        const MergeSettings settings{1, 1.5, .125, .5};
        std::uint64_t work{};
        unsigned completedPhases{};
        bool readjusted{}, inserted{};
        for (unsigned phase = 0; phase < (blocked ? 1U : 10U); ++phase) {
            const auto before = f.host.snapshot();
            const auto snapshot = f.population();
            require(snapshot.population.has_value(), "merge observes both independent actors");
            const auto& population = *snapshot.population;
            const auto observed = trafficObservation(before, population);
            const auto frame = trafficFrame(origin + Vec3{0, 0, -1}, observed.guide);
            const auto used = f.navigation.used();
            const auto choice = evaluateMerge(
                population, {frame, -1.8, 1.8}, observed, {1, 2}, settings, f.navigation);
            work += f.navigation.used() - used;
            const bool aligned = std::abs(before.state.velocity.x - .5) <= settings.speedTolerance;
            require(choice.preference
                        && choice.preference->stage
                               == (aligned ? TrafficStage::joinFlow : TrafficStage::matchFlow)
                        && bool(choice.preference->normal) == aligned,
                    "match speed before selecting the lane's lateral axis");
            if (blocked) {
                f.intent = choice.preference->composition();
                const auto result = f.prepare({population, 0, {}, nullptr, true, f.plane});
                require(result.status == MovementStatus::refused
                            && result.refusal == MovementRefusal::collision && !f.execution
                            && f.host.physicsSteps == 0 && f.host.appliedCommands == 0,
                        "a moving opening does not override physical obstruction");
                break;
            }
            advanceTraffic(f, population, *choice.preference, before);
            ++completedPhases;
            const auto after = f.host.snapshot();
            const auto body = observedBodyBox(f);
            const auto front = stream.observe(after.time);
            const auto rearX =
                std::fma(rear.front().velocity.x, after.time, rear.front().initial.x);
            require(body && front && after.owner == LocalFixture::grant
                        && bool(after.state.support) == ground
                        && front->state.position.x - .2 - body->maximum().x >= settings.minimumGap
                        && body->minimum().x - rearX - .2 >= settings.minimumGap,
                    "the admitted body retains both margins and the same owner");
            if (aligned) {
                require(after.state.position.z < before.state.position.z,
                        "the observed body moves into the lane once its speed is aligned");
            } else if (phase == 0) {
                require(after.state.position.z == origin.z
                            && std::abs(after.state.velocity.x - .5) <= settings.speedTolerance,
                        "initial speed matching stays in the original lane");
            } else {
                readjusted = true;
            }
            if (aligned && std::abs(after.state.position.z - frame.origin.z) < .18
                && std::abs(after.state.velocity.x - .5) <= settings.speedTolerance) {
                inserted = true;
                break;
            }
        }
        if (!blocked) {
            const auto end = settleSpatialStop(f);
            require(readjusted && inserted && !end.owner && end.state.velocity == Vec3{}
                        && std::abs(end.state.position.z - (origin.z - 1)) < .25
                        && work == 3 * completedPhases,
                    "settle after entering the moving stream");
            std::printf("merge %s guide_work=%llu steps=%llu\n",
                        ground ? "ground" : "volume",
                        static_cast<unsigned long long>(work),
                        static_cast<unsigned long long>(f.host.physicsSteps));
        }
    }
}

class FieldEdgeSource final : public MovementSource {
public:
    FieldEdgeSource(std::shared_ptr<const MovementModel> model,
                    MovementState from,
                    MovementState to)
        : edge_{{0}, {1}, {1}, std::move(model), {from, to, {1}, 2}} {}
    SourceRevision revision() const noexcept override {
        return {154, 1};
    }
    SearchPresence presence(SearchState id, WorkContext&) override {
        return {SearchSourceStatus::ready, id.value <= 1};
    }
    MovementNodeResult state(SearchState id, WorkContext&) override {
        if (id.value > 1)
            return {SearchSourceStatus::invalid, {}};
        return {SearchSourceStatus::ready,
                id.value == 0 ? edge_.request.initial : edge_.request.terminal};
    }
    SearchSourceStatus expand(SearchState id, MovementTransitionSink& sink, WorkContext&) override {
        return emit(id == edge_.from, sink);
    }
    SearchSourceStatus
    incoming(SearchState id, MovementTransitionSink& sink, WorkContext&) override {
        return emit(id == edge_.target, sink);
    }
    MovementLookup describe(SearchAction action, WorkContext&) override {
        return action == edge_.action ? MovementLookup{SearchSourceStatus::ready, edge_}
                                      : MovementLookup{SearchSourceStatus::invalid, {}};
    }

private:
    SearchSourceStatus emit(bool incident, MovementTransitionSink& sink) const {
        return !incident || sink.offer(edge_) ? SearchSourceStatus::ready
                                              : SearchSourceStatus::invalid;
    }
    const MovementTransition edge_;
};

void fieldMotion() {
    for (const bool ground : {true, false}) {
        LocalFixture f(ground);
        const auto initial = f.host.snapshot();
        auto goal = initial.state;
        goal.position = goal.position + Vec3{.75, ground ? 0. : .375, 0};
        const SourceRevision revision{155, 1};
        const auto source = std::make_shared<FieldEdgeSource>(f.model, initial.state, goal);
        // The local fixture outlives this graph; the adapter borrows its actual scene.
        const auto scene = std::shared_ptr<MovementWorld>(&f.scene, [](MovementWorld*) {});
        const MovementSearchGraph graph(source, scene, {65536, 1e-7, 1e-7}, revision);
        const auto built = buildDestinationField(graph, {1}, {8, 8, 65536}, f.navigation, f.memory);
        require(built.field && built.field->size() == 2, "build one physically checked field edge");
        WorkContext context{f.navigation, f.memory};
        for (unsigned phase = 0; phase < 3; ++phase) {
            const auto before = f.host.snapshot();
            const SteeringFieldObservation observed{before,
                                                    {{LocalFixture::frame, before.time}, revision}};
            const bool atGoal = before.state.position.x - initial.state.position.x >= .5;
            const auto result =
                ground ? followSurfaceFlow({observed, atGoal ? Vec3{0, 1, 0} : Vec3{.8, 1, 0}},
                                           {observed, {1}, {0, 1, 0}},
                                           observed,
                                           f.navigation)
                       : followFlowField(*built.field,
                                         graph,
                                         {observed, {atGoal ? 1U : 0U}},
                                         observed,
                                         .9,
                                         context);
            require(result.drive.has_value() && atGoal == (phase == 2),
                    "sample a new location from observed progress");
            f.intent = {};
            f.intent.drive = result.drive;
            if (phase == 0) {
                f.firstPhase();
            } else {
                const auto next = f.continuePhase(true);
                require(next.preparation.status == MovementStatus::ready && next.proposal.command
                            && next.proposal.command->execution() == LocalFixture::grant,
                        "resampling the field keeps the original command owner");
                f.settle(*next.proposal.command, ExecutionEvent::began);
                f.advancePhase(true);
            }
            const auto after = f.host.snapshot();
            require(
                after.owner == LocalFixture::grant && bool(after.state.support) == ground
                    && after.state.position.x > before.state.position.x
                    && (ground ? after.state.position.y == initial.state.position.y
                               : after.state.position.y > before.state.position.y)
                    && (phase < 2 || after.state.velocity == Vec3{}),
                "observed motion follows the support or climbs before the zero field brakes it");
        }
        const auto end = settleSpatialStop(f);
        require(!end.owner && end.state.velocity == Vec3{},
                "the field stop settles through the existing owner");
        std::printf("field %s steps=%llu\n",
                    ground ? "surface" : "volume",
                    static_cast<unsigned long long>(f.host.physicsSteps));
    }
}

SteeringFieldObservation surfaceObservation(const MovementObservation& body) {
    return {body, {{LocalFixture::frame, body.time}, {160, 1}}};
}

void advanceSurfacePhase(LocalFixture& f, const SteeringPlaneRequest& normal) {
    f.intent = {};
    f.intent.normal = normal;
    f.intent.drive = SteeringDriveRequest{
        steeringAlgorithms::moveVelocity, SteeringVelocityTarget{{.75, 0, 0}}, normal.target.epoch};
    if (!f.execution) {
        f.firstPhase();
        return;
    }
    const auto next = f.continuePhase(true);
    require(next.preparation.status == MovementStatus::ready && next.proposal.command
                && next.proposal.command->execution() == LocalFixture::grant,
            "the resampled plane keeps the original movement authority");
    f.settle(*next.proposal.command, ExecutionEvent::began);
    f.advancePhase(true);
}

void surfaceDistanceMotion() {
    LocalSetup setup;
    setup.plane = SteeringPlaneSettings{.75};
    LocalFixture f(false, {}, 12, setup);
    const auto origin = f.host.snapshot().state.position - Vec3{.5, 0, .5};
    const auto normal = *Vec3{1, 0, 1}.unit();
    const double desired = .45;
    for (unsigned phase = 0; phase < 2; ++phase) {
        const auto before = f.host.snapshot();
        const auto current = surfaceObservation(before);
        const auto distance = dot(before.state.position - origin, normal);
        const SteeringSurfaceReference sample{
            current, SteeringSurfacePlane{before.state.position - normal * distance, normal}};
        const auto resolved = followSurface(sample, current, desired, f.navigation);
        require(resolved.normal.has_value(), "the host observes the oblique wall");
        advanceSurfacePhase(f, *resolved.normal);
        const auto after = f.host.snapshot();
        require(std::abs(dot(after.state.position - origin, normal) - desired)
                        < std::abs(distance - desired)
                    && after.state.position.x > before.state.position.x
                    && after.owner == LocalFixture::grant,
                "measured wall distance converges while the agent moves tangentially");
    }
    const auto end = settleSpatialStop(f);
    const auto distance = dot(end.state.position - origin, normal);
    require(!end.owner && end.state.velocity == Vec3{} && std::abs(distance - desired) < .08,
            "wall tracking settles at the observed stop under the same authority");
    std::printf("surface distance=%.9f steps=%llu\n",
                distance,
                static_cast<unsigned long long>(f.host.physicsSteps));
}

void terrainClearanceMotion() {
    LocalSetup setup;
    setup.plane = SteeringPlaneSettings{.75};
    LocalFixture f(false, {}, 12, setup);
    const auto origin = f.host.snapshot().state.position;
    const TerrainFollowingSettings settings{{0, 1, 0}, .75, .5};
    const auto height = [&](double x) {
        return origin.y - settings.clearance + (x - origin.x) * .5;
    };
    for (unsigned phase = 0; phase < 3; ++phase) {
        const auto before = f.host.snapshot();
        const auto current = surfaceObservation(before);
        const auto position = before.state.position;
        const SteeringSurfaceReference sample{
            current,
            SteeringSurfacePlane{{position.x, height(position.x), position.z}, {-.5, 1, 0}}};
        const auto resolved = followTerrain(sample, current, settings, f.navigation);
        require(resolved.normal.has_value(), "the host observes a finite sloping terrain plane");
        advanceSurfacePhase(f, *resolved.normal);
        const auto after = f.host.snapshot();
        require(after.state.position.x > position.x && after.state.position.y > position.y
                    && std::abs(after.state.position.y - height(after.state.position.x)
                                - settings.clearance)
                           < 1e-7
                    && after.owner == LocalFixture::grant,
                "actual climb over the slope preserves vertical clearance");
    }
    const auto observed = f.host.snapshot();
    const auto current = surfaceObservation(observed);
    const auto missing = followTerrain({current, {}}, current, settings, f.navigation);
    require(missing.status == SteeringStatus::missingFieldSample && !missing.normal,
            "a lost terrain sample does not supply a new command");
    const auto end = settleSpatialStop(f);
    const auto clearance = end.state.position.y - height(end.state.position.x);
    require(!end.owner && end.state.velocity == Vec3{}
                && std::abs(clearance - settings.clearance) < 1e-7,
            "the last proved brake preserves clearance after loss of coverage");
    std::printf("terrain clearance=%.9f steps=%llu\n",
                clearance,
                static_cast<unsigned long long>(f.host.physicsSteps));
}

// An authored contact patch constrains the reference point to a fixed
// vertical plane. BoxBodyWorld still verifies the full physical envelope.
// Only continuous contact is supported here. No landing or wall acquisition.
class WallContactWorld final : public ForceWorld, public GroundContacts {
public:
    explicit WallContactWorld(Aabb patch)
        : geometry_({1}, LocalFixture::source, {0, -10, 0}, {.2, .2, .2}, false, 0, 24),
          patch_(patch) {}
    static constexpr MovementSupport grip{2};
    const BodyBoxes& shape() const noexcept {
        return geometry_.shape;
    }
    SourceRevision revision() const noexcept override {
        return geometry_.revision();
    }
    Vec3 gravity() const noexcept override {
        return geometry_.gravity();
    }
    double plane() const noexcept override {
        return patch_.minimum().x;
    }
    std::optional<MovementSupport> contact(Vec3 position, Vec3 velocity) const override {
        if (velocity.x != 0 || patch_.classify(position) != PointRelation::inside)
            return {};
        return grip;
    }
    bool covers(const Aabb& box) const override {
        return patch_.classify(box.minimum()) == PointRelation::inside
               && patch_.classify(box.maximum()) == PointRelation::inside;
    }
    MovementBodyCheck
    validateActual(MovementBody body, MovementTrajectory& path, WorkContext& context) override {
        if (!context.work.consume(1))
            return geometry_.answer(MovementStatus::workLimit);
        const auto whole = path.bounds(0, path.duration());
        if (whole.status != MovementStatus::ready)
            return geometry_.answer(whole.status);
        if (!whole.bounds || !covers(*whole.bounds))
            return geometry_.answer(MovementStatus::refused, MovementRefusal::support);
        return geometry_.validateActual(body, path, context);
    }
    MovementBodyCheck validate(const MovementCandidate& candidate,
                               MovementTrajectory& path,
                               WorkContext& context) override {
        const auto& request = candidate.request();
        const auto& program = candidate.program();
        if (program.contact != MovementContact::continuousSupport
            || program.initialVelocityChange != Vec3{} || program.terminalVelocityChange != Vec3{}
            || request.initial.hostState != 0 || request.terminal.hostState != 0)
            return geometry_.answer(MovementStatus::unsupported, MovementRefusal::capability);
        if (request.initial.support != grip || request.terminal.support != grip)
            return geometry_.answer(MovementStatus::refused, MovementRefusal::support);
        return validateActual(request.body, path, context);
    }

private:
    BoxBodyWorld geometry_;
    Aabb patch_;
};

void climbingMotion() {
    for (const bool blocked : {false, true}) {
        WallContactWorld scene(*Aabb::fromCorners({0, -1, -2}, {0, blocked ? .125 : 2., 2}));
        const LinearNeighbor neighbor(scene.shape(), localNeighbor(true, {}, 8));
        ForceHost host(scene,
                       scene,
                       {1},
                       {{}, {}, WallContactWorld::grip, 0},
                       settings(1000, 4, ForceConstraint::support),
                       nullptr,
                       nullptr,
                       &neighbor,
                       ForceLocalSettings{LocalFixture::frame, 124, 1});
        ForceSteeringWorld world(host);
        const auto model =
            MovementBuilder()
                .kinematics({4, 10, 6, 2}, MovementMetric::spatial)
                .objective({1, 0, 0})
                .contacts(MovementContact::continuousSupport, EndpointSupport::required)
                .velocityTransfer({})
                .controlAcceleration(20)
                .build({159, 1})
                .model;
        require(bool(model), "host supplies a continuous contact movement");
        const auto configuration = LocalFixture::configurationFor({});
        NavigationBuilder builder;
        builder.body({1}, world).configuration(configuration);
        SteeringRegistry registry;
        Memory memory;
        WorkBudget navigation(credits), physics(credits);
        WorkContext scratch{navigation, memory}, physical{physics, memory};
        std::optional<MovementExecution> execution;
        const auto submit = [&](const MovementCommand& command, ExecutionEvent event) {
            const auto receipt = host.submit(command, physical);
            require(receipt.status == ExecutionReceiptStatus::applied
                        && execution->acknowledge(receipt).event == event,
                    "the wall motion uses the original receipt protocol");
        };
        for (unsigned phase = 0; phase < 3; ++phase) {
            const auto before = host.snapshot();
            const auto current = surfaceObservation(before);
            const SteeringVectorSample guide{current, Vec3{.5, .75, phase == 0 ? 0. : .25}};
            const ClimbSupportSample support{{current, WallContactWorld::grip, {1, 0, 0}},
                                             model->revision()};
            const auto result =
                climbDirection(guide, support, current, model->revision(), navigation);
            require(result.drive.has_value(), "the observed body has the authorized wall contact");
            SteeringComposition intent{};
            intent.drive = result.drive;
            const auto sample = neighbor.sample(before, scratch);
            require(sample.population.has_value(), "a coherent wall neighborhood is available");
            const AvoidancePhaseInput avoidance{
                *sample.population, 0, {}, nullptr, true, AvoidanceVelocityPlane{{1, 0, 0}, 0, 0}};
            if (phase == 0) {
                const auto built = builder.buildSteeringExecution(execution,
                                                                  world,
                                                                  model,
                                                                  registry,
                                                                  intent,
                                                                  before,
                                                                  .5,
                                                                  LocalFixture::grant,
                                                                  navigation,
                                                                  memory,
                                                                  &avoidance,
                                                                  world.boundaryPermit());
                if (blocked) {
                    require(built.status == MovementStatus::refused
                                && built.refusal == MovementRefusal::support && !execution
                                && host.appliedCommands == 0 && host.physicsSteps == 0,
                            "finite wall contact refuses the unsupported phase before effect");
                    break;
                }
                require(built.status == MovementStatus::ready && execution,
                        "the host admits a supported climb");
                const auto start = execution->propose(before, .125);
                require(start.command.has_value(), "publish the first climb command");
                submit(*start.command, ExecutionEvent::began);
            } else {
                const auto next = builder.continueSteeringExecution(*execution,
                                                                    world,
                                                                    model,
                                                                    registry,
                                                                    intent,
                                                                    before,
                                                                    .5,
                                                                    &avoidance,
                                                                    world.boundaryPermit());
                require(next.preparation.status == MovementStatus::ready && next.proposal.command
                            && next.proposal.command->execution() == LocalFixture::grant,
                        "refresh the wall observation without transferring authority");
                submit(*next.proposal.command, ExecutionEvent::began);
            }
            for (unsigned step = 0; step < 4; ++step) {
                const auto move = execution->propose(host.snapshot(), .125);
                require(move.command.has_value(), "advance the supported climb");
                submit(*move.command, ExecutionEvent::advanced);
                const auto observed = host.snapshot();
                require(observed.state.position.x == 0
                            && observed.state.support == WallContactWorld::grip
                            && observed.state.position.y > before.state.position.y,
                        "independently integrated motion stays attached and climbs");
            }
        }
        if (blocked)
            continue;
        require(execution->requestInterruption().event == ExecutionEvent::interruptionRequested,
                "request an observed wall stop");
        const auto stop = execution->propose(host.snapshot(), .125);
        require(stop.command.has_value(), "wall braking command is available");
        const auto pending = host.submit(*stop.command, physical);
        require(execution->acknowledge(pending).event == ExecutionEvent::awaitingReceipt,
                "wall braking remains owned until settled");
        for (unsigned step = 0; step < 8 && host.snapshot().owner; ++step)
            host.safetyTick(.125, physical);
        const auto receipt =
            host.reconcile(stop.command->execution(), stop.command->sequence(), physical);
        const auto end = host.snapshot();
        require(execution->acknowledge(receipt).event == ExecutionEvent::interrupted && !end.owner
                    && end.state.support == WallContactWorld::grip && end.state.velocity == Vec3{}
                    && end.state.position.x == 0 && end.state.position.y > .75
                    && end.state.position.z > 0,
                "braking settles on the same wall with no support loss");
        std::printf("climb height=%.9f steps=%llu\n",
                    end.state.position.y,
                    static_cast<unsigned long long>(host.physicsSteps));
    }
}

void avoidRegionExit() {
    for (const bool ground : {true, false}) {
        LocalFixture f(ground);
        const auto origin = f.host.snapshot().state.position;
        const Vec3 halfZone{.25, .25, .25};
        const auto zone = *Aabb::fromCorners(origin - halfZone, origin + halfZone);
        const auto initial = observedBodyBox(f);
        require(initial && zone.classify(initial->minimum()) == PointRelation::inside
                    && zone.classify(initial->maximum()) == PointRelation::inside,
                "start with the full body inside a policy zone");
        const std::array exits{origin + Vec3{1.25, 0, 0}, origin + Vec3{-1, 0, 0}};
        const auto selected = selectExit(f, exits);
        require(selected.target && selected.target->position == exits.back()
                    && zone.classify(selected.target->position) == PointRelation::outside,
                "select the nearer acceptable point outside the policy zone");
        f.intent = {};
        f.intent.target = selected.target->view();
        f.intent.linear = steeringAlgorithms::arrive;
        require(prepareLocal(f).status == MovementStatus::ready && f.execution,
                "prepare the explicit exit from a policy zone");
        f.tick(ExecutionEvent::began);
        f.advancePhase(true);
        require(zone.classify(f.host.snapshot().state.position) == PointRelation::outside,
                "the reference point exits after the nominal phase");
        const auto end = settleSpatialStop(f);
        const auto outside = observedBodyBox(f);
        require(outside && !outside->overlaps(zone) && end.state.velocity == Vec3{} && !end.owner
                    && bool(end.state.support) == ground,
                "the full body clears the zone and stops through a physical receipt");

        LocalFixture settled(ground);
        const auto safe = settled.host.snapshot();
        const auto remoteZone =
            *Aabb::fromCorners(origin + Vec3{1, -.25, -.25}, origin + Vec3{2, .25, .25});
        const auto body = observedBodyBox(settled);
        require(body && !body->overlaps(remoteZone),
                "the body starts outside a remote policy zone");
        const auto stay = selectExit(settled, {}, PointRelation::inside);
        require(stay.target && stay.target->position == safe.state.position,
                "a body already in the acceptable complement needs no exit");
        settled.intent = {};
        settled.intent.target = stay.target->view();
        settled.intent.linear = steeringAlgorithms::arrive;
        const auto held = prepareLocal(settled);
        require(held.status == MovementStatus::ready && held.preference.velocity == Vec3{}
                    && settled.execution,
                "the outside body prepares a stationary phase");
        settled.tick(ExecutionEvent::began);
        settled.advancePhase(true);
        require(settleSpatialStop(settled).state == safe.state && !settled.host.snapshot().owner,
                "the body outside the policy zone stays in place");
    }
}

void avoidRegionDetour() {
    const std::array velocities{
        Vec3{0, 0, -1}, Vec3{1, 0, -1}, Vec3{1, 0, 0}, Vec3{1, 0, 1}, Vec3{0, 0, 1}, Vec3{}};
    for (const bool ground : {true, false}) {
        LocalFixture f(ground);
        const auto initial = f.host.snapshot();
        const auto origin = initial.state.position;
        const auto exclusion =
            *Aabb::fromCorners(origin + Vec3{.5, -.25, -.25}, origin + Vec3{.75, .25, .25});
        f.scene.physics.obstacles = {exclusion};
        const auto goal = origin + Vec3{1.5, 0, 0};
        constexpr double goalTolerance = .125;
        f.intent.target.position = goal;
        const auto straight = prepareLocal(f);
        require(straight.status == MovementStatus::refused
                    && straight.refusal == MovementRefusal::collision && !f.execution
                    && f.host.snapshot().state == initial.state && f.host.physicsSteps == 0,
                "a direct approach through the exclusion is refused before effects");
        bool projected = false;
        for (std::size_t phase = 0; phase < velocities.size(); ++phase) {
            const auto before = f.host.snapshot();
            const bool retain = phase + 1 != velocities.size();
            f.intent = {};
            f.intent.drive = SteeringDriveRequest{steeringAlgorithms::moveVelocity,
                                                  SteeringVelocityTarget{velocities[phase]},
                                                  {LocalFixture::frame, before.time}};
            if (phase == 0) {
                const auto first = prepareLocal(f);
                require(first.status == MovementStatus::ready && first.avoidedVelocity
                            && f.execution,
                        "prepare the first host-supplied detour phase");
                projected = (*first.avoidedVelocity - velocities[phase]).length() > 1e-7;
                f.tick(ExecutionEvent::began);
            } else {
                const auto next = f.continuePhase(retain);
                require(next.preparation.status == MovementStatus::ready && next.proposal.command
                            && next.preparation.avoidedVelocity
                            && next.proposal.command->execution() == LocalFixture::grant,
                        "prepare each subsequent detour under the same authority");
                projected =
                    projected
                    || (*next.preparation.avoidedVelocity - velocities[phase]).length() > 1e-7;
                f.settle(*next.proposal.command, ExecutionEvent::began);
            }
            for (unsigned step = 0; step < 4; ++step) {
                f.tick(step == 3 && !retain ? ExecutionEvent::completed : ExecutionEvent::advanced);
                const auto body = observedBodyBox(f);
                require(body && !body->overlaps(exclusion),
                        "the observed body clears the exclusion");
            }
        }
        const auto end = f.host.snapshot();
        const auto error = (end.state.position - goal).length();
        std::printf("spatial detour %s error=%.9f time=%.9f\n",
                    ground ? "ground" : "volume",
                    error,
                    end.time);
        require(projected && error <= goalTolerance && end.state.velocity == Vec3{} && end.time == 3
                    && f.host.physicsSteps == 24 && !end.owner && bool(end.state.support) == ground,
                "the projected detour arrives in the goal region and settles at rest");
    }
}

void avoidRegionRefusals() {
    for (const bool ground : {true, false}) {
        LocalFixture f(ground);
        const auto before = f.host.snapshot();
        const auto origin = before.state.position;
        f.scene.physics.obstacles = {
            *Aabb::fromCorners(origin + Vec3{-.5, -.25, -.25}, origin + Vec3{-.35, .25, .25})};
        const std::array exits{origin + Vec3{1.25, 0, 0}, origin + Vec3{-1, 0, 0}};
        auto selected = selectExit(f, exits);
        require(selected.target && selected.target->position == exits.back(),
                "select the near exit before attempting the sweep");
        f.intent = {};
        f.intent.linear = steeringAlgorithms::arrive;
        selected.target->motion->sampledAt -= .125;
        selected.target->motion->validUntil -= .125;
        f.intent.target = selected.target->view();
        const auto stale = prepareLocal(f);
        require(stale.status == MovementStatus::stale
                    && stale.preference.status == SteeringStatus::staleTarget && !f.execution,
                "a stale exit observation is refused");
        selected = selectExit(f, exits);
        require(selected.target.has_value(), "refresh the exit candidates at the current epoch");
        f.intent.target = selected.target->view();
        const auto blocked = prepareLocal(f);
        const auto unchanged = f.host.snapshot();
        require(
            blocked.status == MovementStatus::refused
                && blocked.refusal == MovementRefusal::collision && !f.execution
                && unchanged.state == before.state && unchanged.time == before.time
                && unchanged.version == before.version && !unchanged.owner
                && f.host.appliedCommands == 0,
            "the exit preference does not bypass a physical obstruction or retry another point");
    }
}

void externalMotion() {
    const auto config = externalSettings();
    Fixture conflict({2, 0, 0}, {}, settings(), config);
    const auto initial = conflict.host.snapshot();
    const auto denied = conflict.beginTo({{4, 5, 0}, {}, {}, 0});
    const auto untouched = conflict.host.snapshot();
    require(denied.status == ExecutionReceiptStatus::declined
                && denied.problem.movement == MovementStatus::unsupported
                && denied.problem.refusal == MovementRefusal::coverage
                && untouched.state == initial.state && untouched.version == initial.version
                && untouched.time == initial.time && !untouched.owner,
            "the actual crossing is denied before the first effect");
    const auto proof = conflict.host.externalDepartureRefusal(denied);
    require(proof && proof == conflict.neighbor->boundsRevision(),
            "the correlated no-effect refusal carries the observed neighbor bound");
    WorkBudget empty(0);
    WorkContext unavailable{empty, conflict.memory};
    const auto unknown = conflict.host.reconcile(denied.execution, denied.sequence, unavailable);
    require(unknown.status == ExecutionReceiptStatus::unknown
                && !conflict.host.externalDepartureRefusal(unknown),
            "an unknown receipt cannot authorize an exclusion for the same command");
    conflict.neighbor->revokeBounds();
    require(!conflict.host.externalDepartureRefusal(denied),
            "revoking the neighbor bound retires the departure refusal");

    Fixture bypass({2, 0, 0}, {}, settings(), config);
    const MovementState goal{{4, 5, 4}, {}, {}, 0};
    require(bypass.beginTo(goal).status == ExecutionReceiptStatus::applied,
            "the host admits a distinct path with a stationary reserve");
    for (unsigned i = 0; i < 20 && bypass.host.snapshot().owner; ++i) {
        const auto next = bypass.execution->propose(bypass.host.snapshot(), .125);
        require(next.command.has_value(), "the owner proposes a physical interval");
        const auto receipt = bypass.host.submit(*next.command, bypass.physical);
        require(receipt.status == ExecutionReceiptStatus::applied,
                "the whole applied interval is proved");
        bypass.execution->acknowledge(receipt);
        const auto self = bypass.host.snapshot();
        const auto peer = bypass.neighbor->observe(self.time);
        require(peer && !peer->owner && peer->state.position.z == .125 * self.time
                    && (self.state.position - peer->state.position).length() > .74,
                "the independent body moves at its own velocity and remains separated");
    }
    require(bypass.execution->report().phase == ExecutionPhase::completed
                && bypass.host.snapshot().state == goal && !bypass.host.snapshot().owner,
            "terminal receipt releases the physically observed arrival");
}

void externalStopping() {
    Fixture fixture({2, 0, 0}, {}, settings(), externalSettings());
    require(fixture.beginTo({{4, 5, 4}, {}, {}, 0}).status == ExecutionReceiptStatus::applied,
            "guarded motion begins");
    fixture.requestStop();
    const auto before = fixture.host.snapshot();
    fixture.finishStop();
    const auto after = fixture.host.snapshot();
    require(after.time == before.time + .5 && after.state.position == Vec3{.5, 5, 0}
                && after.state.velocity == Vec3{} && !after.owner && fixture.host.physicsSteps == 4,
            "the original host integrates the verified full brake and confirms a rest hold");
}

void loseExternalObservation(Fixture& fixture) {
    require(fixture.beginTo({{4, 5, 4}, {}, {}, 0}).status == ExecutionReceiptStatus::applied,
            "the first observation covers the proposed departure");
    const auto tick = fixture.execution->propose(fixture.host.snapshot(), .125);
    require(tick.command.has_value(), "first guarded physical tick");
    const auto applied = fixture.host.submit(*tick.command, fixture.physical);
    fixture.execution->acknowledge(applied);
    require(applied.status == ExecutionReceiptStatus::applied, "first interval observes the peer");
    const auto beforeRefusal = fixture.host.snapshot();
    const auto next = fixture.execution->propose(beforeRefusal, .125);
    require(next.command.has_value(), "second guarded physical tick");
    const auto refusal = fixture.host.submit(*next.command, fixture.physical);
    fixture.execution->acknowledge(refusal);
    require(refusal.status == ExecutionReceiptStatus::declined
                && refusal.problem.movement == MovementStatus::stale
                && fixture.host.snapshot().version == beforeRefusal.version,
            "expired sensor data declines a tick while preserving the last effect");
    fixture.requestStop();
}

void externalFallback() {
    auto config = externalSettings();
    config.observationsUntil = 0;
    Fixture retained({2, 0, 0}, {}, settings(), config);
    loseExternalObservation(retained);
    retained.finishStop();
    const auto stopped = retained.host.snapshot();
    require(stopped.time == 2 && stopped.state.position == Vec3{4, 5, 4}
                && retained.host.physicsSteps == 16 && !stopped.owner,
            "lost observations preserve the exact admitted phase and its terminal hold");

    for (const bool revoke : {true, false}) {
        Fixture invalidated({2, 0, 0}, {}, settings(), config);
        loseExternalObservation(invalidated);
        if (revoke)
            invalidated.neighbor->revokeBounds();
        else
            invalidated.host.impulse({0, 0, .125});
        const auto before = invalidated.host.snapshot();
        bool failed = false;
        try {
            invalidated.host.safetyTick(.125, invalidated.physical);
        } catch (const std::runtime_error&) {
            failed = true;
        }
        const auto unresolved = invalidated.host.reconcile(
            invalidated.stop->execution(), invalidated.stop->sequence(), invalidated.physical);
        const auto after = invalidated.host.snapshot();
        require(failed && unresolved.status == ExecutionReceiptStatus::unknown
                    && unresolved.problem.movement == MovementStatus::stale
                    && after.owner == before.owner && after.time == before.time
                    && after.state == before.state,
                "revocation or a pose change prevents any effect under the retained proof");
    }

    config.observationsUntil = 1;
    Fixture clock({}, {}, settings(), config);
    clock.host.idleTick(1, clock.physical);
    loseExternalObservation(clock);
    const auto before = clock.host.snapshot();
    bool inexact = false;
    try {
        clock.host.safetyTick(.05, clock.physical);
    } catch (const std::runtime_error&) {
        inexact = true;
    }
    require(inexact && clock.host.physicsProblem().movement == MovementStatus::stale
                && clock.host.snapshot().time == before.time
                && clock.host.snapshot().version == before.version,
            "a rounded clock cannot shift the retained phase relative to the neighbor");
    clock.finishStop(); // A subsequent explicit, representable tick can still use the proof.
}

void externalLimits() {
    const auto check =
        [](LinearNeighborSettings config, MovementStatus expected, MovementRefusal reason) {
            Fixture fixture({2, 0, 0}, {}, settings(), std::move(config));
            const auto before = fixture.host.snapshot();
            const auto receipt = fixture.beginTo({{4, 5, 4}, {}, {}, 0});
            require(receipt.status == ExecutionReceiptStatus::declined
                        && receipt.problem.movement == expected && receipt.problem.refusal == reason
                        && fixture.host.snapshot().version == before.version
                        && fixture.memory.live == 0,
                    "failed proof keeps the old observation and releases scratch");
        };
    auto config = externalSettings();
    config.population.horizon = 2;
    check(config, MovementStatus::unsupported, MovementRefusal::duration);
    config = externalSettings();
    config.coverage.reset();
    check(config, MovementStatus::unsupported, MovementRefusal::coverage);
    config = externalSettings();
    config.neighbors.maximumRetainedBytes = 0;
    check(config, MovementStatus::memoryLimit, MovementRefusal::none);
    config = externalSettings();
    config.trace.maximumScratchBytes = 0;
    check(config, MovementStatus::memoryLimit, MovementRefusal::none);
}
void maintenance() {
    for (double clock : {22., 1e6, std::ldexp(1., 40)}) {
        Fixture f({}, {0, -10, 0});
        f.host.idleTick(clock, f.physical);
        const Vec3 residual{0, -std::ldexp(1., -49), std::ldexp(1., -51)};
        f.host.impulse(residual);
        const auto before = f.host.snapshot();
        const auto quantum = std::nextafter(clock, std::numeric_limits<double>::infinity()) - clock;
        require(before.time + residual.length() / f.config.brakingAcceleration == before.time,
                "fixture braking duration is absorbed by the current clock");
        const auto checks = f.world.actualCalls;
        const auto steps = f.host.physicsSteps;
        const auto commands = f.host.appliedCommands;
        f.host.idleTick(.05, f.physical);
        const auto after = f.host.snapshot();
        require(after.time == before.time + quantum && after.state.velocity == Vec3{}
                    && !after.owner && f.host.physicsSteps == steps + 1
                    && f.world.actualCalls == checks + 2 && f.host.appliedCommands == commands
                    && f.host.appliedForce().length() <= f.config.maximumForce,
                "tiny residual uses a real validated bounded-force interval without navigation");
        f.host.idleTick(.05, f.physical);
        require(f.host.snapshot().time > after.time && f.host.snapshot().state == after.state,
                "physical gravity hold continues after representable braking");
    }
    {
        Fixture f({}, {});
        f.host.idleTick(std::ldexp(1., 52), f.physical);
        f.host.impulse({1e-15, 0, 0});
        const auto before = f.host.snapshot();
        bool refused = false;
        try {
            f.host.idleTick(.05, f.physical);
        } catch (const std::runtime_error&) {
            refused = true;
        }
        require(refused && f.host.physicsProblem().movement == MovementStatus::numericRange
                    && f.host.snapshot().state == before.state
                    && f.host.snapshot().time == before.time,
                "clock quantum beyond requested step refuses without growing the tick");
    }
    {
        ForceMotion constant{{1e12, -1e12, 7}, {}, {}, {}, 0};
        const auto box = constant.bounds(-10, 1e6);
        require(box && box->minimum() == constant.position && box->maximum() == constant.position
                    && constant.sample(1e6).position == constant.position,
                "exact whole-interval stationary bound");
        require(!constant.bounds(1, 0)
                    && !constant.bounds(0, std::numeric_limits<double>::infinity()),
                "invalid stationary intervals still refused");
        constant.velocity = {1e-12, 0, 0};
        require(!constant.stationary(), "no near-zero approximation or tolerance shortcut");
    }
    for (Vec3 gravity : std::array{Vec3{0, -10, 0}, Vec3{2, -6, 3}, Vec3{}}) {
        Fixture f({3, 4, 0}, gravity);
        require(f.begin().status == ExecutionReceiptStatus::applied, "free fixture begin");
        f.requestStop();
        f.finishStop();
        f.execution.reset();
        f.model.reset();
        const auto settled = f.host.snapshot();
        for (unsigned i = 0; i < 40; ++i)
            f.host.idleTick(.125, f.physical);
        const auto held = f.host.snapshot();
        require(held.time > settled.time && held.state == settled.state && !held.owner,
                "time advances with force-supported stable pose, no candidate retained");
        require(f.host.appliedForce() == gravity * (-f.config.mass),
                "holding force balances actual gravity");
    }
    Fixture arrival({}, {0, -10, 0});
    require(arrival.begin(true).status == ExecutionReceiptStatus::applied, "arrival admitted");
    for (unsigned tick = 0;
         tick < 100 && arrival.execution->report().phase != ExecutionPhase::completed;
         ++tick) {
        auto p = arrival.execution->propose(arrival.host.observe({1}, arrival.physical), .125);
        require(bool(p.command), "arrival command");
        arrival.execution->acknowledge(arrival.host.submit(*p.command, arrival.physical));
    }
    require(arrival.execution->report().phase == ExecutionPhase::completed,
            "actual airborne arrival");
    const auto state = arrival.host.snapshot().state;
    require(arrival.host.appliedForce() == arrival.world.gravity() * (-arrival.config.mass),
            "holding force already selected at normal authority release");
    for (unsigned i = 0; i < 40; ++i)
        arrival.host.idleTick(.125, arrival.physical);
    require(arrival.host.snapshot().state == state && !arrival.host.snapshot().owner,
            "arrival remains stable under gravity");
}
void capabilities() {
    require(defaultJourneySettings().physics.constraint == ForceConstraint::support
                && defaultJourneySettings().physics.valid(),
            "owned Ground configuration declares its capability");
    {
        Fixture f({0, -2, 0}, {0, -10, 0}, settings(30, 20));
        require(f.begin().status == ExecutionReceiptStatus::applied,
                "marginal hover force admitted");
        f.requestStop();
        const auto before = f.host.snapshot();
        f.finishStop(.05);
        const auto after = f.host.snapshot();
        require(after.time - before.time > .39 && after.time - before.time < .41,
                "force-limited braking uses feasible acceleration, not requested twenty");
    }
    {
        Fixture f({2, 0, 0}, {0, -10, 0}, settings(30, 20));
        require(f.begin().status == ExecutionReceiptStatus::applied, "transverse actuator case");
        f.requestStop();
        f.finishStop(.05);
        require(std::abs(f.host.snapshot().time - 2 / std::sqrt(125.)) < 1e-7,
                "transverse gravity shares the force ball");
    }
    {
        Fixture f({0, 2, 0}, {0, -10, 0}, settings(30, 40));
        require(f.begin().status == ExecutionReceiptStatus::applied,
                "gravity-assisted actuator case");
        f.requestStop();
        f.finishStop(.05);
        require(std::abs(f.host.snapshot().time - .08) < 1e-7, "gravity-assisted force limit");
    }
    {
        Fixture f({2, 0, 0}, {0, -10, 0}, settings(19));
        const auto receipt = f.begin();
        require(receipt.status == ExecutionReceiptStatus::declined
                    && receipt.problem.refusal == MovementRefusal::capability
                    && !f.host.snapshot().owner,
                "cannot hold gravity without sufficient force");
    }
    {
        Fixture f({2, 0, 0}, {0, -10, 0}, settings(1000, 4, ForceConstraint::support));
        const auto receipt = f.begin();
        require(receipt.status == ExecutionReceiptStatus::declined && !f.host.snapshot().owner,
                "support actuator cannot claim unsupported free endpoint");
    }
    auto bad = settings();
    bad.settlingSpeedTolerance = -1;
    require(!bad.valid(), "invalid event tolerance");
    bad = settings();
    bad.constraint = static_cast<ForceConstraint>(99);
    require(!bad.valid(), "invalid constraint capability");
}
template <class Callback>
void refused(Callback configure, MovementStatus expected) {
    Fixture f({4, 0, 0});
    require(f.begin().status == ExecutionReceiptStatus::applied, "refusal fixture begin");
    f.requestStop();
    configure(f);
    const auto before = f.host.snapshot();
    bool failed = false;
    try {
        f.host.safetyTick(.125, f.physical);
    } catch (const std::exception&) {
        failed = true;
    }
    require(failed && f.host.snapshot().state == before.state
                && f.host.snapshot().time == before.time && f.host.snapshot().owner
                && f.host.stopping(),
            "refused tick keeps actual state/authority, no fake stop");
    require(f.host.physicsProblem().movement == expected, "typed physical refusal");
}
void validity() {
    refused(
        [](auto& f) {
            f.world.obstacles = {*Aabb::fromCorners({1, 4, -1}, {2, 6, 1})};
            ++f.world.version.revision;
        },
        MovementStatus::refused);
    refused(
        [](auto& f) {
            f.world.hook = [&f](auto&, auto&) -> std::optional<MovementBodyCheck> {
                auto answer = f.world.answer(MovementStatus::ready);
                answer.coverage = MovementCoverage::endpoints;
                return answer;
            };
        },
        MovementStatus::unsupported);
    refused(
        [](auto& f) {
            f.world.hook = [&f](auto&, auto&) -> std::optional<MovementBodyCheck> {
                ++f.world.version.revision;
                return {};
            };
        },
        MovementStatus::stale);
    {
        Fixture f({3, 0, 0});
        require(f.begin().status == ExecutionReceiptStatus::applied, "revision fixture");
        f.requestStop();
        f.host.safetyTick(.125, f.physical);
        f.host.impulse({0, 1, 0});
        f.world.field = {2, -8, 0};
        ++f.world.version.revision;
        f.finishStop();
        const auto before = f.host.snapshot();
        f.host.idleTick(.125, f.physical);
        require(f.host.snapshot().state == before.state,
                "perturbation/world change recomputes from actual body");
    }
    {
        Fixture f;
        require(f.begin().status == ExecutionReceiptStatus::applied, "idle collision fixture");
        f.requestStop();
        f.finishStop();
        const auto before = f.host.snapshot();
        f.world.obstacles = {*Aabb::fromCorners(before.state.position - Vec3{1, 1, 1},
                                                before.state.position + Vec3{1, 1, 1})};
        ++f.world.version.revision;
        bool failed = false;
        try {
            f.host.idleTick(.125, f.physical);
        } catch (const std::exception&) {
            failed = true;
        }
        require(failed && f.host.physicsProblem().refusal == MovementRefusal::collision
                    && f.host.snapshot().time == before.time,
                "edited obstacle never gets a false stable idle tick");
    }
    {
        Fixture f;
        require(f.begin().status == ExecutionReceiptStatus::applied, "repair fixture");
        f.requestStop();
        f.world.hook = [&f](auto&, auto&) -> std::optional<MovementBodyCheck> {
            auto answer = f.world.answer(MovementStatus::ready);
            answer.coverage = MovementCoverage::endpoints;
            return answer;
        };
        bool failed = false;
        try {
            f.host.safetyTick(.125, f.physical);
        } catch (const std::exception&) {
            failed = true;
        }
        require(failed, "partial coverage refused before explicit repair");
        f.world.hook = {};
        f.finishStop();
        require(f.host.physicsProblem().issue == ExecutionIssue::none,
                "a later explicit successful physical tick clears the prior diagnostic");
    }
}
void resources() {
    refused(
        [](auto& f) {
            require(f.physics.consume(f.physics.limit() - f.physics.used()),
                    "consume physical grant");
        },
        MovementStatus::workLimit);
    refused(
        [](auto& f) {
            // The stopping sweep reaches x=2. The midpoint x=1.5 is clear,
            // so this proof needs a subdivision and its bounded scratch.
            f.world.obstacles = {*Aabb::fromCorners({1.85, 4, -1}, {2, 6, 1})};
            ++f.world.version.revision;
            f.memory.refuse = true;
        },
        MovementStatus::allocationFailure);
    refused(
        [](auto& f) {
            f.world.hook = [&f](auto&, auto& c) -> std::optional<MovementBodyCheck> {
                static_cast<void>(c.work.consume(c.work.limit()));
                return f.world.answer(MovementStatus::ready);
            };
        },
        MovementStatus::workLimit);
    Fixture f;
    require(f.begin().status == ExecutionReceiptStatus::applied, "resource fixture");
    require(f.navigation.consume(f.navigation.limit() - f.navigation.used()),
            "consume navigation grant");
    f.requestStop();
    const auto used = f.navigation.used();
    const auto applications = f.host.appliedCommands;
    f.host.submit(*f.stop, f.physical);
    require(f.host.appliedCommands == applications, "duplicate stop never reapplies");
    f.finishStop();
    require(f.navigation.used() == used && f.memory.live == 0,
            "physical stop needs no navigation renewal or retained workspace");
    const auto before = f.physics.used();
    for (unsigned i = 0; i < 8; ++i)
        f.host.idleTick(.125, f.physical);
    std::printf(
        "free control stop_time=%.17g physics_steps=%llu idle_work=%llu host_bytes=%zu scratch_peak=%zu\n",
        f.host.snapshot().time,
        static_cast<unsigned long long>(f.host.physicsSteps),
        static_cast<unsigned long long>(f.physics.used() - before),
        sizeof(ForceHost),
        f.memory.peak);
}
void compoundBody() {
    const auto box = [](Vec3 low, Vec3 high) { return *Aabb::fromCorners(low, high); };
    const std::array parts{box({-.25, -.25, -.25}, {.25, .25, .25}),
                           box({-.25, -.25, 1.25}, {.25, .25, 1.75})};
    const BodyBoxes compound(parts, sizeof(parts));
    const auto copy = compound;
    require(copy.parts().data() == compound.parts().data()
                && compound.retainedBytes() == sizeof(parts)
                && compound.envelope().maximum() == parts.back().maximum(),
            "bounded, shared local shapes and merged domain envelope");
    bool storageRefused = false;
    try {
        static_cast<void>(BodyBoxes(parts, sizeof(parts) - 1));
    } catch (const std::length_error&) {
        storageRefused = true;
    }
    require(storageRefused, "compound shape checks the storage quota");
    BoxBodyWorld world({1}, {114, 1}, {}, Vec3{.25, .25, .25}, false, 0, 0);
    const ForceMotion motion{{}, {2, 0, 0}, {}, {}};
    ForceTrajectory path(motion, 0, 2);
    const auto model =
        MovementBuilder(demonstration::flying({8, 8, 8, 8}, {1, 0, 0}, 8)).build({115, 1}).model;
    const MovementRequest request{
        {{}, motion.velocity, {}, 0}, {{4, 0, 0}, motion.velocity, {}, 0}, {1}, 2};
    Memory memory;
    WorkBudget work(credits);
    WorkContext context{work, memory};
    const auto predicted = [&] {
        return prepareMovement(*model, request, world, {4096, 1e-7, 1e-7}, work, memory);
    };
    const auto actual = [&] { return world.validateActual({1}, path, context); };
    world.obstacles = {box({1.75, -.125, 1.375}, {2.25, .125, 1.625})};
    require(predicted().status == MovementStatus::ready && actual().status == MovementStatus::ready,
            "center box alone clears offset obstacle");
    world.shape = compound;
    ++world.version.revision;
    const auto plannedCollision = predicted();
    const auto actualCollision = actual();
    require(plannedCollision.refusal == MovementRefusal::collision && !plannedCollision.candidate
                && actualCollision.status == MovementStatus::refused
                && actualCollision.refusal == MovementRefusal::collision
                && actualCollision.source == world.revision(),
            "both paths witness contact on the offset part");

    world.obstacles = {box({1.75, -.125, .625}, {2.25, .125, .875})};
    ++world.version.revision;
    require(predicted().status == MovementStatus::ready && actual().status == MovementStatus::ready,
            "both paths clear obstacle in the gap");
    memory.refuse = true;
    require(actual().status == MovementStatus::ready && memory.live == 0,
            "first conclusive interval does not allocate scratch");
    memory.refuse = false;
    WorkBudget tooFewCredits(5);
    WorkContext shortContext{tooFewCredits, memory};
    require(world.validateActual({1}, path, shortContext).status == MovementStatus::workLimit
                && tooFewCredits.exhausted(),
            "pair quota cannot skip a part");
    world.maximumSubdivision = 2;
    world.obstacles = {box({1.25, -.125, 1.375}, {1.375, .125, 1.625})};
    ++world.version.revision;
    require(predicted().refusal == MovementRefusal::collision
                && actual().refusal == MovementRefusal::collision,
            "a later interval witnesses contact after an inconclusive grazing bound");
    world.maximumSubdivision = 0;
    world.obstacles = {box({1.75, -.125, .25}, {2.25, .125, .375})};
    ++world.version.revision;
    require(predicted().refusal == MovementRefusal::collision
                && actual().refusal == MovementRefusal::collision,
            "exactly representable touching faces witness contact");
    auto subUlpRequest = request;
    auto subUlpMotion = motion;
    subUlpMotion.position.z = -std::ldexp(1., -56);
    subUlpRequest.initial.position.z = subUlpMotion.position.z;
    subUlpRequest.terminal.position.z = subUlpMotion.position.z;
    ForceTrajectory subUlpPath(subUlpMotion, 0, 2);
    const auto ambiguous =
        prepareMovement(*model, subUlpRequest, world, {4096, 1e-7, 1e-7}, work, memory);
    require(ambiguous.refusal == MovementRefusal::coverage && !ambiguous.candidate
                && world.validateActual({1}, subUlpPath, context).refusal
                       == MovementRefusal::coverage
                && memory.live == 0,
            "sub-ULP separation stays indeterminate under the declared bound");
}

// Independent affine reference and monotone Cayley parameter. These fixture
// controls are supplied by the host and are never built into the kernel.
struct YawFixtureTrace final : MovementTrajectory, YawSweep {
    explicit YawFixtureTrace(std::optional<MovementSupport> support) : support(support) {}

    std::optional<MovementSupport> support;
    SourceRevision version{308, 1};
    YawChart chart{YawChart::opposite};
    double initial{-1}, terminal{1};
    bool covered{true};

    double duration() const noexcept override {
        return 1;
    }
    double height() const noexcept {
        return support ? .125 : 3.;
    }
    static double longitudinal(double time) noexcept {
        return std::fma(2, time, -1);
    }
    MovementState state(double time) const noexcept {
        const auto parameter = std::lerp(initial, terminal, time);
        return {{0, height(), longitudinal(time)},
                {0, 0, 2},
                support,
                std::bit_cast<std::uint64_t>(parameter)};
    }
    MovementSampleResult sample(double time) override {
        const auto pose = state(time);
        return {MovementStatus::ready,
                {pose.position, pose.velocity, {}, pose.hostState, MovementSampleContact{support}}};
    }
    MovementBoundsResult bounds(double begin, double end) override {
        if (!(begin >= 0 && begin <= end && end <= duration()))
            return {MovementStatus::invalidInput, {}};
        using interval_detail::down;
        using interval_detail::up;
        return {MovementStatus::ready,
                Aabb::fromCorners({0, height(), down(longitudinal(begin))},
                                  {0, height(), up(longitudinal(end))})};
    }
    std::optional<YawRange> yawRange(double begin, double end) const noexcept override {
        if (!covered || !(begin >= 0 && begin <= end && end <= duration()))
            return {};
        const auto first = std::lerp(initial, terminal, begin);
        const auto last = std::lerp(initial, terminal, end);
        return YawRange::fromCayley(std::min(first, last), std::max(first, last), chart);
    }
};

struct YawFixtureModel final : MovementModel {
    explicit YawFixtureModel(YawFixtureTrace& trace) : trace(trace) {}

    YawFixtureTrace& trace;
    SourceRevision revision() const noexcept override {
        return trace.version;
    }
    MovementPrediction predict(const MovementRequest& request, Vec3, WorkContext&) const override {
        if (request.duration != trace.duration() || request.initial != trace.state(0)
            || request.terminal != trace.state(trace.duration()))
            return {MovementStatus::unsupported, MovementRefusal::capability, {}};
        return {MovementStatus::ready,
                MovementRefusal::none,
                {{},
                 {},
                 1,
                 0,
                 trace.support ? MovementContact::continuousSupport
                               : MovementContact::endpointSupport}};
    }
    MovementSampleResult
    sample(const MovementCandidate&, double time, WorkContext&) const override {
        return trace.sample(time);
    }
    MovementBoundsResult
    bounds(const MovementCandidate&, double begin, double end, WorkContext&) const override {
        return trace.bounds(begin, end);
    }
};

struct YawFixtureWorld final : BoxBodyWorld {
    YawFixtureWorld(BoxBodyWorld world, const YawFixtureModel& model)
        : BoxBodyWorld(std::move(world)), model(model) {}

    const YawFixtureModel& model;
    MovementBodyCheck validate(const MovementCandidate& candidate,
                               MovementTrajectory& path,
                               WorkContext& context) override {
        if (candidate.modelRevision() != model.revision())
            return answer(MovementStatus::unsupported, MovementRefusal::capability);
        return validateBody(candidate, path, context, &model.trace);
    }
    MovementBodyCheck
    validateActual(MovementBody actual, MovementTrajectory& path, WorkContext& context) override {
        return validateActualBody(actual, path, context, &model.trace);
    }
};

void orientedBodySweep(bool supported) {
    constexpr MovementBody body{1};
    const auto box = [](Vec3 low, Vec3 high) { return *Aabb::fromCorners(low, high); };
    const std::array parts{box({-.125, -.125, -.125}, {.125, .125, .125}),
                           box({.875, -.125, -.125}, {1.125, .125, .125})};
    YawFixtureTrace trace(supported ? std::optional{MovementSupport{1}} : std::nullopt);
    const YawFixtureModel model(trace);
    YawFixtureWorld world(
        BoxBodyWorld(
            body, {307, 1}, {0, -8, 0}, BodyBoxes(parts, sizeof(parts)), false, trace.height(), 4),
        model);
    const auto obstacle = [&](double x, double z) {
        const Vec3 center{x, trace.height(), z}, half{.0625, .0625, .0625};
        return box(center - half, center + half);
    };
    world.obstacles = {obstacle(-1, 0)};
    Memory memory;
    WorkBudget work(credits);
    WorkContext context{work, memory};
    const auto actual = [&] { return world.validateActual(body, trace, context); };
    const auto prepared = [&] {
        const MovementRequest request{
            trace.state(0), trace.state(trace.duration()), body, trace.duration()};
        return prepareMovement(model, request, world, {4096, 1e-7, 1e-7}, work, memory);
    };
    // At +/-90 degrees the displaced box lies along Z; the -X obstacle
    // can only be touched between the two individually free poses.
    for (const auto time : {0., trace.duration()}) {
        const auto pose = trace.yawRange(time, time);
        const auto reference = trace.bounds(time, time);
        require(pose && reference.bounds, "endpoint poses have complete bounds");
        for (const auto& part : parts) {
            const auto placed = pose->outer(*reference.bounds, part);
            require(placed && !placed->overlaps(world.obstacles.front()),
                    "both endpoint placements are separated from the obstacle");
        }
    }
    require(actual().refusal == MovementRefusal::collision
                && prepared().refusal == MovementRefusal::collision,
            "preparation and actual sweep witness the mid-turn contact");

    trace.chart = YawChart::direct;
    ++trace.version.revision;
    ++world.version.revision;
    memory.peak = memory.live;
    const auto before = work.used();
    require(actual().status == MovementStatus::ready, "the opposite arc proves separation");
    const auto orientedWork = work.used() - before;
    const auto orientedPeak = memory.peak;
    memory.peak = memory.live;
    const auto fixedStart = work.used();
    require(world.BoxBodyWorld::validateActual(body, trace, context).status
                == MovementStatus::ready,
            "fixed boxes clear the same obstacle");
    const auto fixedWork = work.used() - fixedStart;
    require(orientedWork > 0 && orientedPeak == 0 && memory.peak == 0
                && prepared().status == MovementStatus::ready,
            "the conclusive sweep uses no scratch allocation and prepares a candidate");
    std::printf(
        "yaw sweep support=%d fixed_work=%llu yaw_work=%llu shape_bytes=%zu sweep_peak=%zu\n",
        supported,
        static_cast<unsigned long long>(fixedWork),
        static_cast<unsigned long long>(orientedWork),
        world.shape.retainedBytes(),
        orientedPeak);

    WorkBudget shortWork(orientedWork - 1);
    WorkContext shortContext{shortWork, memory};
    require(world.validateActual(body, trace, shortContext).status == MovementStatus::workLimit,
            "a short sweep grant refuses before completing the oriented check");

    // This obstacle is inside the coarse independent translation/yaw
    // bounds. Along the actual arc the offset center has z=p-sin(yaw),
    // with |p-sin(yaw)| <= 1 and each local half-axis at most 1/8.
    world.obstacles = {obstacle(.8, 1.375)};
    ++world.version.revision;
    memory.peak = memory.live;
    require(actual().status == MovementStatus::ready && memory.peak > 0 && memory.live == 0,
            "subdivision certifies a clear arc and releases its scratch");

    trace.initial = trace.terminal = .5;
    ++trace.version.revision;
    world.obstacles = {obstacle(.6, -.8)};
    ++world.version.revision;
    require(actual().refusal == MovementRefusal::collision,
            "the inner cube witnesses contact in a noncardinal pose");
    trace.covered = false;
    ++trace.version.revision;
    ++world.version.revision;
    const auto missing = actual();
    require(missing.status == MovementStatus::unsupported
                && missing.refusal == MovementRefusal::coverage
                && prepared().refusal == MovementRefusal::coverage,
            "a missing orientation interval cannot authorize either path");
    require(!YawRange::fromCayley(-2, 0, YawChart::direct)
                && !YawRange::fromCayley(1, -1, YawChart::opposite),
            "invalid chart parameters cannot produce a bound");
}

struct YawExecutionFixture {
    static constexpr MovementBody body{1};
    static constexpr SourceRevision authority{311, 1};
    static constexpr double duration = 2, step = .25;
    static constexpr std::size_t bytes = 1 << 16;
    inline static const MovementChecks checks{bytes, 1e-7, 1e-7};
    static constexpr YawActuatorSettings angular{YawChart::direct, 4, 16};

    static BodyBoxes shape() {
        const std::array parts{*Aabb::fromCorners({-.125, -.125, -.125}, {.125, .125, .125}),
                               *Aabb::fromCorners({.875, -.125, -.125}, {1.125, .125, .125})};
        return BodyBoxes(parts, sizeof(parts));
    }
    static MovementState state(bool supported, double z, double parameter) {
        return {{0, supported ? .125 : 3., z},
                {},
                supported ? std::optional{MovementSupport{1}} : std::nullopt,
                std::bit_cast<std::uint64_t>(parameter)};
    }
    Memory memory;
    WorkBudget navigation{credits}, physical{credits};
    WorkContext context{physical, memory};
    MovementState initial, terminal;
    SceneWorld world;
    ForceHost host;
    std::shared_ptr<const MovementModel> model = std::make_shared<YawExecutionModel>(angular);
    std::optional<MovementExecution> execution;

    YawExecutionFixture(bool supported, bool oriented)
        : initial(state(supported, -1, oriented ? -1. : 0.)),
          terminal(state(supported, 1, oriented ? 1. : 0.)),
          world(BoxBodyWorld(body, {312, 1}, {0, -8, 0}, shape(), false, initial.position.y, 8),
                supported ? std::vector<Platform>{{-4, 4, -6, 6}} : std::vector<Platform>{}),
          host(world,
               world,
               body,
               initial,
               settings(
                   1000, 4, supported ? ForceConstraint::support : ForceConstraint::freeSpace)) {
        world.domain = Aabb::fromCorners({-3, -1, -8}, {3, 6, 8});
        if (oriented)
            world.physics.yaw = YawActuatorProfile{model->revision(), angular};
    }
    MovementPreparation prepare() {
        return prepareMovement(
            *model, {initial, terminal, body, duration}, world, checks, navigation, memory);
    }
    MovementCommand command() {
        const auto proposal = execution->propose(host.snapshot(), step);
        require(proposal.command.has_value(), "oriented execution proposes a command");
        return *proposal.command;
    }
    MovementCommand beginCommand() {
        auto prepared = prepare();
        require(prepared.candidate.has_value(), "admit the authored oriented phase");
        execution.emplace(model,
                          *prepared.candidate,
                          world,
                          MovementExecutionSettings{1e-7, 1e-7, 1e-7, step, bytes},
                          authority,
                          navigation,
                          memory);
        return command();
    }
    void obstacle(double x, double z) {
        const Vec3 center{x, initial.position.y, z}, half{.0625, .0625, .0625};
        world.physics.obstacles = {*Aabb::fromCorners(center - half, center + half)};
        ++world.physics.version.revision;
    }
};

struct YawExecutionCost {
    std::uint64_t navigation, physical;
    std::size_t peak;
};

YawExecutionCost yawExecution(bool supported, bool oriented, bool interrupt = false) {
    YawExecutionFixture fixture(supported, oriented);
    auto& host = fixture.host;
    if (!supported) {
        host.idleTick(fixture.step, fixture.context);
        require(host.snapshot().state == fixture.initial,
                "idle hover preserves the initial orientation");
    }
    const auto startTime = host.snapshot().time;
    const auto begin = fixture.beginCommand();
    const auto began = host.submit(begin, fixture.context);
    require(fixture.execution->acknowledge(began).event == ExecutionEvent::began,
            "one movement authority admits the combined phase");
    const auto checkPose = [&](const MovementObservation& observed) {
        const auto u = (observed.time - startTime) / fixture.duration;
        const auto expected = oriented ? -1 + 6 * u * u - 4 * u * u * u : 0;
        require(std::bit_cast<double>(observed.state.hostState) == expected
                    && observed.state.position.z == -1 + 6 * u * u - 4 * u * u * u,
                "observed position and yaw match the independent cubic at the same clock");
    };
    checkPose(host.snapshot());
    const auto advance = [&] {
        const auto command = fixture.command();
        const auto receipt = host.submit(command, fixture.context);
        const auto observed = host.snapshot();
        require(receipt.observation && force_detail::sameObservation(*receipt.observation, observed)
                    && observed.owner
                           == (command.final() ? std::nullopt : std::optional{fixture.authority}),
                "the applied receipt publishes the integrated pose and owner atomically");
        checkPose(observed);
        const auto version = observed.version;
        const auto repeated = host.submit(command, fixture.context);
        require(repeated.observation
                    && force_detail::sameObservation(*repeated.observation, observed)
                    && host.snapshot().version == version,
                "replaying a receipt leaves the physical pose untouched");
        const auto result = fixture.execution->acknowledge(receipt);
        require(result.event
                    == (command.final() ? ExecutionEvent::completed : ExecutionEvent::advanced),
                "observed yaw matches the model and advances the same authority");
    };
    if (interrupt) {
        advance();
        advance();
        fixture.execution->requestInterruption();
        const auto stop = fixture.command();
        require(stop.kind() == MovementCommandKind::interrupt
                    && fixture.execution->acknowledge(host.submit(stop, fixture.context)).event
                           == ExecutionEvent::awaitingReceipt,
                "interruption waits for the admitted physical rest");
        for (unsigned i = 0; i < fixture.duration / fixture.step && host.stopping(); ++i) {
            require(host.snapshot().owner == fixture.authority,
                    "angular stop keeps the original authority until rest");
            host.safetyTick(fixture.step, fixture.context);
            checkPose(host.snapshot());
        }
        const auto applied = host.reconcile(stop.execution(), stop.sequence(), fixture.context);
        require(applied.observation
                    && force_detail::sameObservation(*applied.observation, host.snapshot())
                    && fixture.execution->acknowledge(applied).event == ExecutionEvent::interrupted,
                "the interruption receipt publishes the observed angular and linear rest");
    } else {
        for (unsigned i = 0; i < fixture.duration / fixture.step; ++i)
            advance();
        require(fixture.execution->arrival().has_value(), "oriented motion arrives");
    }
    require(host.snapshot().state == fixture.terminal && !host.snapshot().owner
                && host.snapshot().time == startTime + fixture.duration,
            "the integrated body reaches the declared terminal rest");
    if (!supported) {
        host.idleTick(fixture.step, fixture.context);
        require(host.snapshot().state == fixture.terminal, "idle hover preserves the final angle");
    }
    require(fixture.memory.live == 0 && fixture.memory.peak <= fixture.bytes,
            "oriented execution keeps its bounded temporary allocation");
    return {fixture.navigation.used(), fixture.physical.used(), fixture.memory.peak};
}

void compareYawExecution(bool supported) {
    const auto fixed = yawExecution(supported, false);
    const auto oriented = yawExecution(supported, true);
    yawExecution(supported, true, true);
    // In this clear scene the additional whole-phase validation uses at
    // most four host credits and requires no extra dynamic scratch.
    require(oriented.navigation == fixed.navigation && oriented.physical <= fixed.physical + 4
                && oriented.peak <= fixed.peak && sizeof(std::optional<YawPhase>) <= 64,
            "the clear oriented phase stays within the reference resource ceilings");
    std::printf(
        "yaw execution support=%d nav=%llu/%llu host=%llu/%llu peak=%zu/%zu phase_bytes=%zu\n",
        supported,
        static_cast<unsigned long long>(fixed.navigation),
        static_cast<unsigned long long>(oriented.navigation),
        static_cast<unsigned long long>(fixed.physical),
        static_cast<unsigned long long>(oriented.physical),
        fixed.peak,
        oriented.peak,
        sizeof(YawPhase));
}

void yawExecutionRefusals() {
    YawExecutionFixture fixture(false, true);
    fixture.world.physics.yaw->settings.maximumSpeed = 1;
    ++fixture.world.physics.version.revision;
    require(fixture.prepare().refusal == MovementRefusal::velocity,
            "the actuator owns the angular speed limit");
    fixture.world.physics.yaw->settings = fixture.angular;
    fixture.world.physics.yaw->settings.maximumAcceleration = 2;
    ++fixture.world.physics.version.revision;
    require(fixture.prepare().refusal == MovementRefusal::acceleration,
            "the actuator owns the angular acceleration limit");

    fixture.world.physics.yaw->settings = fixture.angular;
    fixture.world.domain = Aabb::fromCorners({-.75, -1, -8}, {.75, 6, 8});
    ++fixture.world.physics.version.revision;
    require(fixture.prepare().refusal == MovementRefusal::coverage,
            "the world checks the rotating body, not just its center");
    fixture.world.domain = Aabb::fromCorners({-3, -1, -8}, {3, 6, 8});
    fixture.obstacle(1, 0);
    require(fixture.prepare().refusal == MovementRefusal::collision,
            "the production world refuses the displaced hitbox at the intermediate angle");

    fixture.obstacle(1, -2);
    const auto begin = fixture.beginCommand();
    fixture.host.horizontalGain = -1;
    const auto before = fixture.host.snapshot();
    const auto refused = fixture.host.submit(begin, fixture.context);
    require(refused.status == ExecutionReceiptStatus::declined
                && refused.problem.refusal == MovementRefusal::collision
                && force_detail::sameObservation(fixture.host.snapshot(), before)
                && fixture.host.appliedCommands == 0,
            "the actual force sweep catches a collision before publishing the begin effect");
}

struct MixedFixture {
    static constexpr MovementBody body{1};
    static constexpr SourceRevision authority{122, 1};
    static constexpr double step = .125;
    static constexpr MovementLimits limits{32, 64, 16, 2};
    static constexpr MovementObjective objective{1, 0, 0};
    const MovementChecks checks{1 << 16, 1e-7, 1e-7};
    Memory memory;
    WorkBudget navigation{credits}, physical{credits};
    WorkContext context{physical, memory};
    SceneWorld world{BoxBodyWorld(body, {120, 1}, {0, -8, 0}, {.25, .25, .25}, false, 0, 26),
                     {{0, 6, -2, 2}, {10, 16, -2, 2}}};
    const MovementState initial{{2, 0, 0}, {}, MovementSupport{1}, 0};
    const MovementState launch{{4, 0, 0}, {}, MovementSupport{1}, 0};
    const MovementState airStart{{4, 4, 0}, {0, 3, 0}, {}, 0};
    const MovementState airEnd{{12, 4, 0}, {0, -3, 0}, {}, 0};
    const MovementState landing{{12, 0, 0}, {}, MovementSupport{2}, 0};
    const MovementState goal{{14, 0, 0}, {}, MovementSupport{2}, 0};
    const ForceBodySettings config = settings(160, 8, ForceConstraint::mixedContacts);
    ForceHost host{world, world, body, initial, config};
    std::optional<MovementExecution> execution;

    MixedFixture() {
        world.mixedContactTolerance = 1e-6;
        world.domain = Aabb::fromCorners({-2, -1, -4}, {18, 9, 4});
    }
    static std::shared_ptr<const MovementModel> model(const MovementDescription& description,
                                                      std::uint64_t revision) {
        auto created = MovementBuilder(description).build({121, revision});
        require(bool(created.model), "mixed fixture model");
        return std::move(created.model);
    }
    MovementSequencePreparation prepare() {
        const auto ground = model(demonstration::walking(limits, objective), 1);
        const auto air = model(demonstration::flying(limits, objective, 64), 2);
        const auto link = model(demonstration::dashing(limits, objective), 3);
        const std::array phases{MovementPhase{ground, {}, 1, launch},
                                MovementPhase{link, {}, 2, airStart},
                                MovementPhase{air, {}, 2, airEnd},
                                MovementPhase{link, {}, 2, landing},
                                MovementPhase{ground, {}, 1, {}}};
        return MovementSequenceBuilder()
            .phases(phases)
            .checks(checks)
            .limits({8, 1 << 18, 1 << 18})
            .prepare({initial, goal, body}, world, nullptr, {122, 2}, navigation, memory);
    }
    void start() {
        auto prepared = prepare();
        require(bool(prepared.sequence), "mixed sequence physically prepared");
        execution.emplace(std::move(prepared.sequence),
                          world,
                          nullptr,
                          MovementExecutionSettings{1e-7, 1e-7, 1e-7, step, 1 << 16},
                          checks,
                          authority,
                          navigation,
                          memory);
    }
    MovementCommand tick() {
        const auto next = execution->propose(host.snapshot(), step);
        require(bool(next.command), "mixed command available");
        const auto receipt = host.submit(*next.command, context);
        if (receipt.problem.issue != ExecutionIssue::none)
            std::fprintf(
                stderr,
                "mixed command failure phase=%zu time=%g issue=%d movement=%d refusal=%d\n",
                execution->report().movementIndex,
                host.snapshot().time,
                static_cast<int>(receipt.problem.issue),
                static_cast<int>(receipt.problem.movement),
                static_cast<int>(receipt.problem.refusal));
        require(receipt.status == ExecutionReceiptStatus::applied
                    && receipt.problem.issue == ExecutionIssue::none,
                "mixed phase integrates and publishes its observation");
        execution->acknowledge(receipt);
        require(host.appliedForce().length() <= config.maximumForce,
                "every observed force is within the configured actuator bound");
        return *next.command;
    }
    void reach(std::size_t phase, double elapsed) {
        for (unsigned tickIndex = 0; tickIndex < 96; ++tickIndex) {
            const auto report = execution->report();
            if (report.movementIndex == phase && report.movementElapsed == elapsed)
                return;
            tick();
        }
        require(false, "expected mixed phase reached");
    }
    MovementCommand stop() {
        execution->requestInterruption();
        const auto before = host.snapshot();
        const auto next = execution->propose(before, step);
        require(next.command && next.command->kind() == MovementCommandKind::interrupt,
                "one authority requests mixed interruption");
        const auto receipt = host.submit(*next.command, context);
        execution->acknowledge(receipt);
        require(receipt.status == ExecutionReceiptStatus::unknown
                    && host.snapshot().state == before.state && host.snapshot().owner == authority,
                "mixed stop request retains the current body and owner");
        return *next.command;
    }
    void settle(const MovementCommand& command) {
        for (unsigned tickIndex = 0; tickIndex < 32 && host.stopping(); ++tickIndex) {
            host.safetyTick(step, context);
            require(host.appliedForce().length() <= config.maximumForce,
                    "mixed braking stays within force limits");
            execution->acknowledge(
                host.reconcile(command.execution(), command.sequence(), context));
        }
        require(execution->report().phase == ExecutionPhase::interrupted && !host.snapshot().owner
                    && host.snapshot().state.velocity == Vec3{},
                "observed mixed stop and release");
    }
};

void trajectoryBounds() {
    const std::array motions{ForceMotion{{1, -2, 3}, {2, -3, .75}, {-1, 2, 0}, {.5, -1, 0}, 1.25},
                             ForceMotion{{-3, 4, -1}, {-.5, 1, 0}, {3, -2, 1}, {-2, 0, .5}, -2.5}};
    const std::array windows{std::array{-4., -1.},
                             std::array{0., 6.},
                             std::array{-2., 3.},
                             std::array{-1., 0.},
                             std::array{0., 0.}};
    const auto components = [](Vec3 value) { return std::array{value.x, value.y, value.z}; };
    for (const auto& motion : motions) {
        const auto position = components(motion.position), velocity = components(motion.velocity);
        const auto acceleration = components(motion.acceleration), jerk = components(motion.jerk);
        for (const auto& [begin, end] : windows) {
            const auto bounds = motion.bounds(motion.originTime + begin, motion.originTime + end);
            require(bool(bounds), "the signed polynomial window has a finite enclosure");
            const auto low = components(bounds->minimum()), high = components(bounds->maximum());
            for (std::size_t axis = 0; axis < low.size(); ++axis) {
                // Independent oracle: evaluate endpoints and derivative
                // roots using Horner's rule in the wider reference type.
                const long double a = jerk[axis] / 2.L, b = acceleration[axis], c = velocity[axis];
                const auto check = [&](long double time) {
                    if (time < begin || time > end)
                        return;
                    const auto point = ((a / 3 * time + b / 2) * time + c) * time + position[axis];
                    require(low[axis] <= point && point <= high[axis],
                            "the envelope contains every analytical extremum");
                };
                check(begin);
                check(end);
                if (a != 0) {
                    const auto discriminant = b * b - 4 * a * c;
                    if (discriminant >= 0) {
                        const auto root = std::sqrt(discriminant);
                        check((-b - root) / (2 * a));
                        check((-b + root) / (2 * a));
                    }
                } else if (b != 0)
                    check(-c / b);
            }
            for (unsigned i = 0; i <= 32; ++i)
                require(
                    bounds->classify(
                        motion.sample(motion.originTime + begin + (end - begin) * i / 32).position)
                        != PointRelation::outside,
                    "the numerical actuator samples remain inside the enclosure");
        }
    }
}

void trajectoryBoundsExtremes() {
    constexpr auto tiny = std::numeric_limits<double>::denorm_min();
    constexpr auto limit = std::numeric_limits<double>::max();
    constexpr auto infinity = std::numeric_limits<double>::infinity();
    const ForceMotion rest{{1, -2, 3}, {}, {}, {}, limit};
    const auto exact = rest.bounds(-limit, limit);
    require(exact && exact->minimum() == rest.position && exact->maximum() == rest.position,
            "an exact constant trajectory retains its plane even at extreme times");
    const ForceMotion motion{{}, {1, -1, 0}, {1, 0, -1}, {-1, 1, 0}, 0};
    const auto subnormal = motion.bounds(-tiny, tiny);
    require(subnormal && subnormal->classify({}) != PointRelation::outside
                && subnormal->classify(motion.sample(-tiny).position) != PointRelation::outside
                && subnormal->classify(motion.sample(tiny).position) != PointRelation::outside,
            "outward rounding covers a subnormal interval spanning zero");
    require(!motion.bounds(1, 0) && !motion.bounds(0, infinity) && !motion.bounds(-limit, limit),
            "reversed, infinite and overflowing time ranges refuse");
    const ForceMotion overflow{{}, {limit, 0, 0}, {}, {}, 0};
    require(!overflow.bounds(0, 2), "a finite coefficient product that overflows refuses");
    const ForceMotion invalid{{}, {infinity, 0, 0}, {}, {}, 0};
    require(!invalid.bounds(0, 0), "a non-finite coefficient refuses even at the origin");
}

void mixedJourney() {
    MixedFixture fixture;
    fixture.start();
    const std::array endpoints{
        fixture.launch, fixture.airStart, fixture.airEnd, fixture.landing, fixture.goal};
    std::size_t reached = 0;
    for (unsigned tickIndex = 0;
         tickIndex < 96 && fixture.execution->report().phase != ExecutionPhase::completed;
         ++tickIndex) {
        const auto command = fixture.tick();
        const auto observed = fixture.host.snapshot();
        require(
            observed.body.value == MixedFixture::body.value
                && (command.final() ? !observed.owner : observed.owner == MixedFixture::authority),
            "same body and owner through all mixed phases");
        if (command.phaseFinal()) {
            require(reached < endpoints.size() && observed.state == endpoints[reached],
                    "integrated phase endpoint preserves support and nonzero air velocity");
            ++reached;
        }
    }
    require(reached == endpoints.size() && fixture.host.snapshot().time == 8
                && fixture.host.canPublishScene() && fixture.host.appliedForce() == Vec3{},
            "arrival rests on the observed receiving platform before publication");
}

void mixedInterruption() {
    for (const std::size_t phase : {0U, 2U, 3U}) {
        MixedFixture fixture;
        fixture.start();
        fixture.reach(phase, .5);
        const auto before = fixture.host.snapshot();
        const auto command = fixture.stop();
        fixture.settle(command);
        const auto after = fixture.host.snapshot();
        require(after.time > before.time && after.state.position != before.state.position,
                "mixed interruption has a finite physical stopping trajectory");
        if (phase == 2) {
            require(!after.state.support && fixture.host.appliedForce() == Vec3{0, 16, 0},
                    "airborne brake releases into a verified gravity hold");
            fixture.host.idleTick(MixedFixture::step, fixture.context);
            require(fixture.host.snapshot().state == after.state,
                    "mixed air rest remains supported by the actual actuator");
        } else if (phase == 3) {
            require(after.state == fixture.landing && fixture.host.appliedForce() == Vec3{},
                    "committed descent finishes at its observed contact");
        } else {
            require(after.state.support == before.state.support
                        && fixture.host.appliedForce() == Vec3{},
                    "supported braking stays on its covered platform");
        }
    }
}

void mixedRefusals() {
    {
        MixedFixture fixture;
        fixture.world.physics.obstacles.push_back(
            *Aabb::fromCorners({3.5, 1.25, -.5}, {4.5, 2, .5}));
        const auto result = fixture.prepare();
        require(result.status == MovementStatus::refused
                    && result.refusal == MovementRefusal::collision && !result.sequence
                    && fixture.host.canPublishScene(),
                "blocked launch has no effect");
    }
    {
        MixedFixture fixture;
        const auto link = MixedFixture::model(
            demonstration::dashing(MixedFixture::limits, MixedFixture::objective), 3);
        auto falseSupport = fixture.launch;
        falseSupport.support.reset();
        const auto labelled =
            prepareMovement(*link,
                            {falseSupport, fixture.airStart, MixedFixture::body, 2},
                            fixture.world,
                            fixture.checks,
                            fixture.navigation,
                            fixture.memory);
        require(labelled.status == MovementStatus::refused
                    && labelled.refusal == MovementRefusal::support,
                "contact observation rejects a falsely airborne anchor");
        auto below = falseSupport;
        below.position.y = -.25;
        const auto penetration = prepareMovement(*link,
                                                 {below, below, MixedFixture::body, 1},
                                                 fixture.world,
                                                 fixture.checks,
                                                 fixture.navigation,
                                                 fixture.memory);
        require(penetration.status == MovementStatus::refused
                    && penetration.refusal == MovementRefusal::support,
                "mixed physical coverage rejects a below-plane body");
    }
    {
        MixedFixture fixture;
        fixture.world.physics.field.x = 1;
        fixture.start();
        const auto before = fixture.host.snapshot();
        const auto next = fixture.execution->propose(before, MixedFixture::step);
        require(bool(next.command), "mixed field capability is checked by the actuator");
        const auto receipt = fixture.host.submit(*next.command, fixture.context);
        require(receipt.status == ExecutionReceiptStatus::declined
                    && receipt.problem.movement == MovementStatus::unsupported
                    && !fixture.host.snapshot().owner
                    && fixture.host.snapshot().state == before.state,
                "unsupported gravity direction cannot commit a mixed command");
    }
    for (const auto expected : {MovementStatus::stale, MovementStatus::workLimit}) {
        MixedFixture fixture;
        fixture.start();
        fixture.reach(3, .5);
        fixture.stop();
        require(!fixture.host.canPublishScene(), "an owned mixed landing blocks publication");
        if (expected == MovementStatus::stale)
            ++fixture.world.physics.version.revision;
        WorkBudget noCredits(0);
        WorkContext limited{noCredits, fixture.memory};
        const auto before = fixture.host.snapshot();
        bool failed = false;
        try {
            fixture.host.safetyTick(MixedFixture::step,
                                    expected == MovementStatus::workLimit ? limited
                                                                          : fixture.context);
        } catch (const std::exception&) {
            failed = true;
        }
        const auto after = fixture.host.snapshot();
        require(failed && fixture.host.physicsProblem().movement == expected
                    && before.state == after.state && before.time == after.time
                    && before.owner == after.owner && fixture.host.stopping(),
                "failed mixed continuation keeps the body and authority at the last receipt");
    }
}

void profile(unsigned count) {
    require(count > 0, "positive trials");
    std::uint64_t work{}, steps{};
    for (unsigned i = 0; i < count; ++i) {
        Fixture f({1, 2, 3});
        require(f.begin().status == ExecutionReceiptStatus::applied, "profile begin");
        f.requestStop();
        f.finishStop();
        for (unsigned t = 0; t < 40; ++t)
            f.host.idleTick(.125, f.physical);
        work += f.physics.used();
        steps += f.host.physicsSteps;
    }
    std::printf("free control profile trials=%u physical_work=%llu physics_steps=%llu\n",
                count,
                static_cast<unsigned long long>(work),
                static_cast<unsigned long long>(steps));
}
}
int main(int argc, char** argv) {
    try {
        require(argc >= 2, "force category");
        const std::string_view category = argv[1];
        if (category == "profile") {
            require(argc == 3, "profile trials");
            unsigned count{};
            const std::string_view value = argv[2];
            const auto parsed = std::from_chars(value.data(), value.data() + value.size(), count);
            require(parsed.ec == std::errc{} && parsed.ptr == value.data() + value.size(),
                    "trial syntax");
            profile(count);
            return 0;
        }
        require(argc == 2, "one force category");
        if (category == "stopping")
            stopping();
        else if (category == "maintenance")
            maintenance();
        else if (category == "capabilities")
            capabilities();
        else if (category == "validity")
            validity();
        else if (category == "resources")
            resources();
        else if (category == "compound-body")
            compoundBody();
        else if (category == "yaw-sweep-ground")
            orientedBodySweep(true);
        else if (category == "yaw-sweep-volume")
            orientedBodySweep(false);
        else if (category == "yaw-execution-ground")
            compareYawExecution(true);
        else if (category == "yaw-execution-volume")
            compareYawExecution(false);
        else if (category == "yaw-execution-refusals")
            yawExecutionRefusals();
        else if (category == "mixed-journey")
            mixedJourney();
        else if (category == "mixed-interruption")
            mixedInterruption();
        else if (category == "trajectory-bounds")
            trajectoryBounds();
        else if (category == "trajectory-bounds-extremes")
            trajectoryBoundsExtremes();
        else if (category == "mixed-refusals")
            mixedRefusals();
        else if (category == "external-motion")
            externalMotion();
        else if (category == "external-stopping")
            externalStopping();
        else if (category == "external-limits")
            externalLimits();
        else if (category == "external-fallback")
            externalFallback();
        else if (category == "local-ground")
            localContinuation(true);
        else if (category == "local-volume")
            localContinuation(false);
        else if (category == "local-fallback") {
            localFallback(true, false);
            localFallback(false, false);
        } else if (category == "local-revoked")
            localFallback(false, true);
        else if (category == "local-brake-refusal")
            localBrakeRefusal();
        else if (category == "hover-stationary")
            hoverStationary();
        else if (category == "hover-recovery")
            hoverRecovery();
        else if (category == "hover-freshness")
            hoverFreshness();
        else if (category == "hover-refusals")
            hoverRefusals();
        else if (category == "hold-radius-recovery")
            holdRadiusRecovery();
        else if (category == "leash-continuous")
            leashContinuous();
        else if (category == "leash-interruption")
            leashInterruption();
        else if (category == "leash-refusals")
            leashRefusals();
        else if (category == "avoid-point")
            avoidPoint();
        else if (category == "wander-motion")
            explorationMotion(false);
        else if (category == "roam-confinement")
            explorationMotion(true);
        else if (category == "flock-motion")
            flockMotion();
        else if (category == "flock-admission")
            flockAdmission();
        else if (category == "formation-motion")
            formationMotion();
        else if (category == "formation-blocked")
            formationBlocked();
        else if (category == "queue-motion")
            queueMotion();
        else if (category == "queue-blocked")
            queueBlocked();
        else if (category == "yield-motion")
            yieldingMotion();
        else if (category == "yield-blocked")
            yieldingBlocked();
        else if (category == "side-motion")
            sideMotion();
        else if (category == "side-blocked")
            sideBlocked();
        else if (category == "lane-motion")
            laneMotion();
        else if (category == "corridor-handoff")
            corridorHandoff();
        else if (category == "corridor-blocked")
            corridorBlocked();
        else if (category == "overtaking-motion")
            overtakingMotion();
        else if (category == "merge-motion")
            mergingMotion(false);
        else if (category == "merge-blocked")
            mergingMotion(true);
        else if (category == "field-motion")
            fieldMotion();
        else if (category == "surface-distance")
            surfaceDistanceMotion();
        else if (category == "terrain-clearance")
            terrainClearanceMotion();
        else if (category == "climbing-motion")
            climbingMotion();
        else if (category == "avoid-region-exit")
            avoidRegionExit();
        else if (category == "avoid-region-detour")
            avoidRegionDetour();
        else if (category == "avoid-region-refusals")
            avoidRegionRefusals();
        else
            throw std::runtime_error("unknown category");
        std::printf("force %s: passed\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "force: %s\n", error.what());
        return 1;
    }
}
