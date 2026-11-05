// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/execution.h>
#include <rgn/planning/search_registry.h>
#include "simulation/force_host.h"
#include "support/execution_capture.h"
#include <cstdio>
#include <set>
#include <string_view>

namespace {
using namespace rgn;
using rgn_tests::GroundScene;
using rgn::studio::simulation::ForceHost;
void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
MovementExecutionSettings settings(double step = .05) {
    return {1e-7, 1e-7, 1e-7, step, 1 << 16};
}
rgn::studio::simulation::ForceBodySettings physics(double scale = 1) {
    return {2,
            1000 * scale,
            20 * scale,
            20 * scale,
            1e-7,
            1e-7,
            1e-7,
            1 << 16,
            rgn::studio::simulation::ForceConstraint::support,
            1e-7};
}
MovementState initial() {
    return {{1, 0, 0}, {}, MovementSupport{1}, 0};
}
MovementRequest walking() {
    return {initial(), {{3, 0, 0}, {}, MovementSupport{1}, 0}, {1}, 1};
}
MovementCandidate candidate(GroundScene& scene,
                            const MovementModel& model,
                            MovementRequest request,
                            WorkBudget& work) {
    auto prepared =
        prepareMovement(model, request, scene.host, {1 << 20, 1e-7, 1e-7}, work, scene.memory);
    require(prepared.status == MovementStatus::ready && prepared.candidate,
            "execution candidate prepared");
    return *prepared.candidate;
}
ExecutionReceipt
apply(MovementExecution& execution, ForceHost& host, WorkContext& physical, double step = .05) {
    const auto observed = host.observe({1}, physical);
    auto proposal = execution.propose(observed, step);
    if (!proposal.command) {
        std::fprintf(stderr,
                     "missing command phase=%d issue=%d movement=%d elapsed=%.17g\n",
                     int(proposal.update.report.phase),
                     int(proposal.update.report.problem.issue),
                     int(proposal.update.report.problem.movement),
                     proposal.update.report.elapsed);
        throw std::runtime_error("execution command emitted");
    }
    auto receipt = host.submit(*proposal.command, physical);
    if (receipt.status == ExecutionReceiptStatus::declined)
        std::fprintf(stderr,
                     "declined command=%d elapsed=%.17g issue=%d movement=%d refusal=%d\n",
                     int(proposal.command->kind()),
                     proposal.command->begin(),
                     int(receipt.problem.issue),
                     int(receipt.problem.movement),
                     int(receipt.problem.refusal));
    execution.acknowledge(receipt);
    return receipt;
}
struct NoCapture {
    void operator()(const MovementCommand&, const MovementObservation&) const noexcept {}
};
template <class Capture = NoCapture>
void run(MovementExecution& execution,
         ForceHost& host,
         WorkContext& physical,
         double step = .05,
         Capture capture = {}) {
    for (unsigned iteration = 0; iteration < 10000; ++iteration) {
        const auto phase = execution.report().phase;
        if (phase == ExecutionPhase::completed || phase == ExecutionPhase::interrupted
            || phase == ExecutionPhase::failed)
            return;
        if (execution.pending()) {
            if (host.stopping())
                host.safetyTick(step, physical);
            const auto& pending = *execution.pending();
            execution.acknowledge(
                host.reconcile(pending.execution(), pending.sequence(), physical));
        } else {
            auto proposal = execution.propose(host.observe({1}, physical), step);
            if (!proposal.command) {
                std::fprintf(stderr,
                             "no command phase=%d issue=%d movement=%d refusal=%d\n",
                             int(execution.report().phase),
                             int(execution.report().problem.issue),
                             int(execution.report().problem.movement),
                             int(execution.report().problem.refusal));
                throw std::runtime_error("fixture command progression");
            }
            const auto receipt = host.submit(*proposal.command, physical);
            execution.acknowledge(receipt);
            if (receipt.status == ExecutionReceiptStatus::applied && receipt.observation)
                capture(*proposal.command, *receipt.observation);
        }
    }
    throw std::runtime_error("fixture execution iteration limit");
}
void protocol() {
    GroundScene scene;
    WorkBudget nav(100000), physicsWork(100000);
    WorkContext physical{physicsWork, scene.memory};
    const auto model = scene.choices[0].model;
    const auto prepared = candidate(scene, *model, walking(), nav);
    ForceHost host(scene.host, scene.host, {1}, initial(), physics());
    MovementExecution execution(
        model, prepared, scene.host, settings(), {80, 1}, nav, scene.memory);
    const auto proposal = execution.propose(host.observe({1}, physical), .05);
    require(bool(proposal.command), "begin proposal");
    require(host.snapshot().state.velocity == Vec3{} && !host.snapshot().owner,
            "proposal does not apply");
    const auto receipt = host.submit(*proposal.command, physical);
    const auto applications = host.appliedCommands;
    auto unknown = receipt;
    unknown.status = ExecutionReceiptStatus::unknown;
    unknown.observation.reset();
    require(execution.acknowledge(unknown).report.phase == ExecutionPhase::awaitingReceipt,
            "unknown outcome retained");
    require(!execution.propose(host.snapshot(), .05).command
                && host.appliedCommands == applications,
            "no implicit replay");
    auto wrong = receipt;
    ++wrong.sequence;
    require(execution.acknowledge(wrong).event == ExecutionEvent::ignored,
            "foreign receipt ignored");
    auto malformed = receipt;
    malformed.observation.reset();
    require(execution.acknowledge(malformed).report.problem.issue == ExecutionIssue::invalidReceipt,
            "missing observation not success");
    malformed = receipt;
    malformed.problem.movement = MovementStatus::refused;
    require(execution.acknowledge(malformed).report.problem.issue == ExecutionIssue::invalidReceipt,
            "inconsistent receipt status not success");
    require(execution.acknowledge(host.reconcile(receipt.execution, receipt.sequence, physical))
                    .report.phase
                == ExecutionPhase::active,
            "outcome reconciled");
    host.submit(*proposal.command, physical);
    require(host.appliedCommands == applications, "target idempotence");
    // The host's atomic claim also protects against another prepared session.
    MovementExecution competing(
        model, prepared, scene.host, settings(), {80, 2}, nav, scene.memory);
    const MovementObservation earlier{{1}, scene.host.revision(), 1, 0, initial(), {}};
    const auto other = competing.propose(earlier, .05);
    require(bool(other.command), "concurrent begin proposal");
    const auto denied = host.submit(*other.command, physical);
    competing.acknowledge(denied);
    require(denied.status == ExecutionReceiptStatus::declined
                && competing.report().authority == ExecutionAuthority::notOwned,
            "second writer refused");
    run(execution, host, physical);
    require(execution.report().phase == ExecutionPhase::completed && !host.snapshot().owner,
            "observed completion");
    require(host.physicsSteps > 0 && host.snapshot().state.position == walking().terminal.position,
            "physics produced endpoint");
    require(execution.acknowledge(receipt).event == ExecutionEvent::ignored,
            "late receipt ignored");
}
SearchState nearest(std::span<const MovementState> states, Vec3 point) {
    std::size_t best = 0;
    double distance = std::numeric_limits<double>::infinity();
    for (std::size_t i = 0; i < states.size(); ++i)
        if (const auto d = (states[i].position - point).length(); d < distance) {
            best = i;
            distance = d;
        }
    return {best};
}
void journeys(rgn_tests::ExecutionCapture* capture = nullptr) {
    for (double step : {.125, .05, .2})
        for (double scale : {.5, 1., 2.})
            for (bool reverse : {false, true}) {
                GroundScene scene(scale, {1000, 0, -1000}, true);
                WorkBudget nav(30000000), physicsWork(30000000);
                WorkContext physical{physicsWork, scene.memory};
                auto source = scene.build(nav, {1000, 1 << 22}, {.75 * scale, scale});
                require(source.status == SearchSourceStatus::ready, "physical journey source");
                const auto start = nearest(source.source->states(),
                                           Vec3{reverse ? 16. : 1., 0, 0} * scale + scene.origin);
                const auto goal = nearest(source.source->states(),
                                          Vec3{reverse ? 1. : 16., 0, 0} * scale + scene.origin);
                MovementSearchSpace space(
                    *source.source, scene.host, goal, {1 << 20, 1e-7, 1e-7}, {81, 1});
                SearchRegistry registry;
                auto search = registry.create(searchAlgorithms::aStar,
                                              space,
                                              start,
                                              nav,
                                              {2000, 20000, 1 << 24},
                                              scene.memory);
                require(bool(search.query), "physical journey search");
                SearchReport route;
                do {
                    route = search.query->advance(4);
                } while (route.status == SearchStatus::inProgress);
                require(route.status == SearchStatus::found, "physical journey route");
                std::vector<SearchPathStep> path(route.pathSize);
                require(search.query->copyPath(path) == SearchCopyStatus::copied,
                        "physical journey path");
                search.query.reset();
                ForceHost host(scene.host,
                               scene.host,
                               {1},
                               source.source->states()[start.value],
                               physics(scale));
                std::set<std::uint64_t> kinds;
                const auto name = "scale=" + std::to_string(scale) + "_step=" + std::to_string(step)
                                  + "_reverse=" + std::to_string(reverse);
                if (capture)
                    capture->geometry(name, scene);
                double maximumPositionError = 0, maximumVelocityError = 0;
                for (std::size_t index = 1; index < path.size(); ++index) {
                    WorkContext context{nav, scene.memory};
                    const auto lookup = space.describe(*path[index].action, context);
                    require(lookup.status == SearchSourceStatus::ready && lookup.transition,
                            "physical action lookup");
                    const auto& transition = *lookup.transition;
                    auto request = transition.request;
                    // Explicitly prepare from actual observation at each junction. No
                    // candidate/physics position is snapped to the sampled graph node.
                    request.initial = host.observe({1}, physical).state;
                    auto prepared = candidate(scene, *transition.model, request, nav);
                    MovementExecution execution(transition.model,
                                                prepared,
                                                scene.host,
                                                settings(step),
                                                {82, index},
                                                nav,
                                                scene.memory);
                    run(execution,
                        host,
                        physical,
                        step,
                        [&](const auto& command, const auto& actual) {
                            if (!capture)
                                return;
                            MovementSample expected{};
                            if (command.final()) {
                                expected.position = request.terminal.position;
                                expected.velocity = request.terminal.velocity;
                                expected.hostState = request.terminal.hostState;
                            } else {
                                const auto result = sampleMovement(*transition.model,
                                                                   prepared,
                                                                   command.end(),
                                                                   scene.host,
                                                                   1 << 16,
                                                                   nav,
                                                                   scene.memory);
                                require(result.status == MovementStatus::ready,
                                        "capture prediction");
                                expected = result.sample;
                            }
                            capture->state(name,
                                           command,
                                           actual,
                                           expected,
                                           rgn_tests::movementLabel(scene, *transition.model),
                                           nav.used(),
                                           physicsWork.used());
                        });
                    if (execution.report().phase != ExecutionPhase::completed)
                        std::fprintf(
                            stderr,
                            "journey failed scale=%g step=%g action=%zu issue=%d movement=%d\n",
                            scale,
                            step,
                            index,
                            int(execution.report().problem.issue),
                            int(execution.report().problem.movement));
                    require(execution.report().phase == ExecutionPhase::completed,
                            "applied observed journey");
                    const auto actual = host.snapshot();
                    maximumPositionError =
                        std::max(maximumPositionError,
                                 (actual.state.position - request.terminal.position).length());
                    maximumVelocityError =
                        std::max(maximumVelocityError,
                                 (actual.state.velocity - request.terminal.velocity).length());
                    require(!actual.owner, "authority released at junction");
                    kinds.insert(transition.model->revision().identity);
                }
                require(kinds == std::set<std::uint64_t>{10, 11, 12} && host.normalContacts > 0,
                        "three physically applied movements/contact");
                require(maximumPositionError <= 1e-7 && maximumVelocityError <= 1e-7,
                        "observed endpoint errors");
                std::printf(
                    "observed scale=%.1f step=%g reverse=%d actions=%zu physics_steps=%llu pos_error=%.9g vel_error=%.9g nav=%llu physics=%llu\n",
                    scale,
                    step,
                    reverse,
                    path.size() - 1,
                    static_cast<unsigned long long>(host.physicsSteps),
                    maximumPositionError,
                    maximumVelocityError,
                    static_cast<unsigned long long>(nav.used()),
                    static_cast<unsigned long long>(physicsWork.used()));
            }
}
void observations() {
    GroundScene scene;
    WorkBudget nav(1000000), physicsWork(1000000);
    WorkContext physical{physicsWork, scene.memory};
    auto model = scene.choices[0].model;
    ForceHost host(scene.host, scene.host, {1}, initial(), physics());
    host.horizontalGain = .5;
    MovementExecution execution(model,
                                candidate(scene, *model, walking(), nav),
                                scene.host,
                                settings(),
                                {83, 1},
                                nav,
                                scene.memory);
    apply(execution, host, physical);
    apply(execution, host, physical);
    require(execution.report().phase == ExecutionPhase::needsInterruption
                && execution.report().problem.issue == ExecutionIssue::deviation,
            "actual actuator mismatch detected");
    require(host.snapshot().state.position.x != 1, "force integration moved body");
    run(execution, host, physical);
    require(execution.report().phase == ExecutionPhase::interrupted, "mismatch physically stopped");
    ForceHost changed(scene.host, scene.host, {1}, initial(), physics());
    MovementExecution world(model,
                            candidate(scene, *model, walking(), nav),
                            scene.host,
                            settings(),
                            {83, 2},
                            nav,
                            scene.memory);
    apply(world, changed, physical);
    apply(world, changed, physical);
    scene.host.physics.obstacles.push_back(*Aabb::fromCorners({2.5, -.5, -.5}, {2.8, 1, .5}));
    ++scene.host.physics.version.revision;
    require(!world.propose(changed.snapshot(), .05).command
                && world.report().problem.movement == MovementStatus::stale,
            "world change stops further motion commands");
    run(world, changed, physical);
    require(world.report().phase == ExecutionPhase::interrupted && !changed.snapshot().owner,
            "stale view interruption");
    scene.host.physics.obstacles.pop_back();
    ++scene.host.physics.version.revision;
    auto old = candidate(scene, *model, walking(), nav);
    ForceHost moved(scene.host, scene.host, {1}, initial(), physics());
    moved.impulse({.1, 0, 0});
    MovementExecution exact(model, old, scene.host, settings(), {83, 3}, nav, scene.memory);
    require(!exact.propose(moved.snapshot(), .05).command
                && exact.report().problem.issue == ExecutionIssue::deviation,
            "no implicit initial-state rebase");
}
void interruptions() {
    GroundScene scene;
    WorkBudget nav(1000000), physicsWork(1000000);
    WorkContext physical{physicsWork, scene.memory};
    auto model = scene.choices[0].model;
    ForceHost ground(scene.host, scene.host, {1}, initial(), physics());
    MovementExecution walk(model,
                           candidate(scene, *model, walking(), nav),
                           scene.host,
                           settings(),
                           {84, 1},
                           nav,
                           scene.memory);
    apply(walk, ground, physical);
    for (unsigned i = 0; i < 5; ++i)
        apply(walk, ground, physical);
    const auto before = ground.snapshot();
    require(before.state.velocity.length() > 0, "moving before interruption");
    walk.requestInterruption();
    apply(walk, ground, physical);
    require(walk.report().phase == ExecutionPhase::awaitingReceipt
                && ground.snapshot().state.velocity == before.state.velocity,
            "stop request is not instant stopping");
    run(walk, ground, physical);
    require(walk.report().phase == ExecutionPhase::interrupted
                && ground.snapshot().time > before.time
                && ground.snapshot().state.velocity == Vec3{},
            "finite ground braking");
    // Stop during flight defers the physical release until the committed jump lands.
    const MovementState a{{3.5, 0, 0}, {}, MovementSupport{1}, 0},
        b{{5.5, 0, 0}, {}, MovementSupport{2}, 0};
    auto jumping = scene.choices[1].model;
    ForceHost air(scene.host, scene.host, {1}, a, physics());
    MovementExecution jump(jumping,
                           candidate(scene, *jumping, {a, b, {1}, 1.5}, nav),
                           scene.host,
                           settings(),
                           {84, 2},
                           nav,
                           scene.memory);
    apply(jump, air, physical);
    for (unsigned i = 0; i < 5; ++i)
        apply(jump, air, physical);
    const auto airborne = air.snapshot();
    require(airborne.state.position.y > 0 && !airborne.state.support, "actual airborne state");
    jump.requestInterruption();
    apply(jump, air, physical);
    require(jump.report().phase == ExecutionPhase::awaitingReceipt && !air.snapshot().state.support,
            "air interruption pending");
    run(jump, air, physical);
    require(jump.report().phase == ExecutionPhase::interrupted
                && air.snapshot().state.support == MovementSupport{2}
                && air.snapshot().time > airborne.time,
            "observed landing before release");
}
struct AllocatingModel final : MovementModel {
    SourceRevision revision() const noexcept override {
        return {99, 1};
    }
    MovementPrediction predict(const MovementRequest&, Vec3, WorkContext&) const override {
        return {MovementStatus::ready,
                MovementRefusal::none,
                {{}, {}, 1, 0, MovementContact::endpointSupport, 0}};
    }
    MovementSampleResult
    sample(const MovementCandidate& c, double t, WorkContext& context) const override {
        try {
            std::pmr::vector<int> scratch(&context.memory);
            scratch.resize(128);
        } catch (const std::bad_alloc&) {}
        return {MovementStatus::ready,
                {c.request().initial.position + c.request().initial.velocity * t,
                 c.request().initial.velocity,
                 {},
                 0}};
    }
    MovementBoundsResult
    bounds(const MovementCandidate& c, double a, double b, WorkContext&) const override {
        const auto first = c.request().initial.position + c.request().initial.velocity * a,
                   last = c.request().initial.position + c.request().initial.velocity * b;
        return {MovementStatus::ready,
                Aabb::fromCorners({std::min(first.x, last.x), 0, 0},
                                  {std::max(first.x, last.x), 0, 0})};
    }
};
void resources() {
    GroundScene scene;
    WorkBudget nav(1000000), physicsWork(1000000);
    WorkContext physical{physicsWork, scene.memory};
    auto model = scene.choices[0].model;
    ForceHost host(scene.host, scene.host, {1}, initial(), physics());
    MovementExecution execution(model,
                                candidate(scene, *model, walking(), nav),
                                scene.host,
                                settings(),
                                {85, 1},
                                nav,
                                scene.memory);
    apply(execution, host, physical);
    require(nav.consume(nav.limit() - nav.used()), "exhaust remaining navigation grant");
    require(!execution.propose(host.snapshot(), .05).command
                && execution.report().problem.movement == MovementStatus::workLimit,
            "exhausted navigation detected");
    run(execution, host, physical);
    require(execution.report().phase == ExecutionPhase::interrupted && nav.used() == nav.limit(),
            "physical stop without renewing navigation credits");
    WorkBudget bounded(100000);
    auto custom = std::make_shared<AllocatingModel>();
    auto r = walking();
    r.initial.velocity = r.terminal.velocity = {1, 0, 0};
    r.terminal.position = {2, 0, 0};
    ForceHost allocating(scene.host, scene.host, {1}, r.initial, physics());
    auto config = settings();
    config.maximumSamplingBytes = 0;
    MovementExecution limited(custom,
                              candidate(scene, *custom, r, bounded),
                              scene.host,
                              config,
                              {85, 2},
                              bounded,
                              scene.memory);
    apply(limited, allocating, physical);
    require(limited.report().phase == ExecutionPhase::needsInterruption
                && limited.report().problem.movement == MovementStatus::memoryLimit,
            "ignored sampling quota latched after applied begin");
    run(limited, allocating, physical);
    require(limited.report().phase == ExecutionPhase::interrupted,
            "sampling refusal does not release moving body");
    WorkBudget actorNav(1000000);
    ForceHost failure(scene.host, scene.host, {1}, initial(), physics());
    MovementExecution actor(model,
                            candidate(scene, *model, walking(), actorNav),
                            scene.host,
                            settings(),
                            {85, 3},
                            actorNav,
                            scene.memory);
    apply(actor, failure, physical);
    auto proposed = actor.propose(failure.snapshot(), .05);
    require(bool(proposed.command), "physical allocation probe command");
    const auto before = failure.snapshot();
    scene.memory.refuse = true;
    const auto denied = failure.submit(*proposed.command, physical);
    scene.memory.refuse = false;
    actor.acknowledge(denied);
    require(denied.status == ExecutionReceiptStatus::declined
                && denied.problem.movement == MovementStatus::allocationFailure
                && failure.snapshot().version == before.version
                && failure.snapshot().state == before.state,
            "host allocation refusal has no new physical effects");
    run(actor, failure, physical);
    require(actor.report().phase == ExecutionPhase::interrupted,
            "stop remains ordered after host allocation refusal");
}
}
int main(int argc, char** argv) {
    try {
        require(argc == 2 || argc == 4, "execution category [--capture path]");
        const std::string_view category = argv[1];
        std::unique_ptr<rgn_tests::ExecutionCapture> capture;
        if (argc == 4) {
            require(category == "journeys" && std::string_view(argv[2]) == "--capture",
                    "capture only for native journeys");
            capture = std::make_unique<rgn_tests::ExecutionCapture>(argv[3], 1 << 20);
        }
        if (category == "protocol")
            protocol();
        else if (category == "journeys")
            journeys(capture.get());
        else if (category == "observations")
            observations();
        else if (category == "interruptions")
            interruptions();
        else if (category == "resources")
            resources();
        else
            throw std::runtime_error("unknown category");
        if (capture)
            capture->close();
        std::printf("execution %s: passed\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "execution: %s\n", error.what());
        return 1;
    }
}
