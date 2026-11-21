// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/navigation.h>
#include <rgn/movement/movement_builder.h>
#include "support/box_world.h"
#include "support/tracking_resource.h"
#include "support/volume_scene.h"
#include "simulation/scene_world.h"
#include "simulation/movement_descriptions.h"
#include <array>
#include <charconv>
#include <cstdio>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace {
using namespace rgn;
using namespace rgn::studio::simulation;
namespace demo = rgn::studio::simulation::demonstration;
constexpr std::uint64_t credits = 100000000;
constexpr MovementSequenceLimits caps{64, 1 << 18, 1 << 18};
void require(bool value, const char* text) {
    if (!value)
        throw std::runtime_error(text);
}
SmoothingSettings settings() {
    return {std::string(smoothingAlgorithms::greedyShortcut), 64, 64, 8, 64, 1 << 18, 1 << 18};
}
SmoothingSettings chainSettings() {
    auto s = settings();
    s.strategy.clear();
    s.chain = {"host.merge-first", std::string(smoothingAlgorithms::greedyShortcut)};
    s.maximumPasses = s.chain.size();
    return s;
}
MovementState state(double x) {
    return {{x, 0, 0}, {}, {}, 0};
}
void expect(const SmoothingPreparation& result, MovementStatus status) {
    if (result.report.status != status)
        std::fprintf(
            stderr, "actual status=%d expected=%d\n", int(result.report.status), int(status));
    require(result.report.status == status, "smoothing status");
    require(bool(result.sequence) == (status == MovementStatus::ready),
            "atomic complete publication");
}
struct MutableModel final : MovementModel {
    std::shared_ptr<const MovementModel> base;
    SourceRevision version{13, 1};
    std::function<double(const MovementRequest&, double)> price;
    bool attestCubic{};
    explicit MutableModel(std::shared_ptr<const MovementModel> value) : base(std::move(value)) {}
    SourceRevision revision() const noexcept override {
        return version;
    }
    std::optional<MovementCubicReference>
    cubicReference(const MovementCandidate& candidate) const noexcept override {
        return attestCubic ? base->cubicReference(candidate) : std::nullopt;
    }
    MovementPrediction predict(const MovementRequest& r, Vec3 g, WorkContext& c) const override {
        auto p = base->predict(r, g, c);
        if (price)
            p.program.cost = price(r, p.program.cost);
        return p;
    }
    MovementSampleResult
    sample(const MovementCandidate& p, double t, WorkContext& c) const override {
        return base->sample(p, t, c);
    }
    MovementBoundsResult
    bounds(const MovementCandidate& p, double a, double b, WorkContext& c) const override {
        return base->bounds(p, a, b, c);
    }
};
struct Queries final : MovementEndpointQueries {
    SourceRevision version{14, 1};
    SourceRevision revision() const noexcept override {
        return version;
    }
    MovementEndpointResult
    resolve(MovementEndpointQuery, const MovementEndpointContext&, WorkContext&) override {
        throw std::runtime_error("resolved endpoint data should not be queried again");
    }
};
struct Fixture {
    rgn_tests::TrackingResource memory;
    rgn_tests::BoxWorld world;
    Queries queries;
    SmoothingRegistry registry;
    std::shared_ptr<const MovementModel> model =
        MovementBuilder(demo::dashing({100, 100, 100, 40}, {1, 1, 0})).build({12, 1}).model;
    std::array<MovementPhase, 3> phases{
        {{model, {}, 2, state(2)}, {model, {}, 2, state(4)}, {model, {}, 2, state(6)}}};
    std::array<std::shared_ptr<const MovementModel>, 1> allowed{model};
    std::vector<std::size_t> fences;
    std::unique_ptr<MovementSequence> input;
    MovementEndpointQueries* endpointQueries{};
    bool allowReshape{};
    std::optional<GroundCorridorSurface> ground;
    Fixture() {
        rebuild();
    }
    void rebuild() {
        rebuild(phases);
    }
    void rebuild(std::span<const MovementPhase> path, MovementState initial = state(0)) {
        WorkBudget work(credits);
        auto p = MovementSequenceBuilder()
                     .phases(path)
                     .checks({65536, 1e-7, 1e-7})
                     .limits(caps)
                     .prepare({initial, path.back().endpoint.value(), {1}},
                              world,
                              endpointQueries,
                              {15, 1},
                              work,
                              memory);
        require(p.status == MovementStatus::ready && p.sequence, "fixture input prepared");
        input = std::move(p.sequence);
    }
    SmoothingPermissions permissions() const {
        SmoothingPermissions value{{16, 1}, allowed, fences, input->revision(), allowReshape};
        value.ground = ground;
        return value;
    }
    SmoothingPreparation smooth(WorkBudget& work,
                                SmoothingSettings s = settings(),
                                MovementSequenceLimits limits = caps) {
        return registry.prepare(*input,
                                permissions(),
                                s,
                                world,
                                endpointQueries,
                                {65536, 1e-7, 1e-7},
                                limits,
                                {17, 1},
                                work,
                                memory);
    }
};
SmoothingSettings curveSettings() {
    auto s = settings();
    s.strategy = smoothingAlgorithms::catmullRom;
    return s;
}
MovementState point(double x, double z) {
    return {{x, 0, z}, {}, {}, 0};
}
void catmullGeometry() {
    Fixture f;
    f.allowReshape = true;
    const std::array path{MovementPhase{f.model, {}, 2, point(1, 0)},
                          MovementPhase{f.model, {}, 2, point(1, 4)}};
    f.rebuild(path);
    WorkBudget work(credits);
    auto result = f.smooth(work, curveSettings());
    expect(result, MovementStatus::ready);
    const auto& first = result.sequence->phases().front();
    const auto& knot = first.candidate.request().terminal;
    require(result.report.changed && result.report.statistics.reshapes == 1
                && std::abs(first.end - 4. / 3) < 1e-14 && knot.position == Vec3{1, 0, 0}
                && (knot.velocity - Vec3{.5, 0, .5}).length() < 1e-14
                && result.sequence->duration() == f.input->duration()
                && result.sequence->cost() == f.input->cost(),
            "unequal chords use square-root intervals and one physical clock");
    const auto middle = sampleMovement(
        *first.model, first.candidate, first.end / 2, f.world, 65536, work, f.memory);
    require(middle.status == MovementStatus::ready
                && (middle.sample.position - Vec3{5. / 12, 0, -1. / 12}).length() < 1e-12,
            "the prepared cubic realizes the proposed tangent, including between knots");

    const std::array interiorPath{MovementPhase{f.model, {}, 2, point(2, 0)},
                                  MovementPhase{f.model, {}, 2, point(2, 2)},
                                  MovementPhase{f.model, {}, 2, point(4, 2)}};
    f.rebuild(interiorPath);
    auto interior = f.smooth(work, curveSettings());
    expect(interior, MovementStatus::ready);
    const auto& segment = interior.sequence->phases()[1];
    const auto sample =
        sampleMovement(*segment.model, segment.candidate, .5, f.world, 65536, work, f.memory);
    require(sample.status == MovementStatus::ready
                && (sample.sample.position - Vec3{2.09375, 0, .40625}).length() < 1e-12,
            "between two interior knots the realized cubic matches the Catmull–Rom segment");
}
void catmullDegenerate() {
    Fixture f;
    f.allowReshape = true;
    auto contact = point(2, 4);
    contact.support = MovementSupport{1};
    auto supported = contact;
    supported.position.z = 6;
    const std::array path{MovementPhase{f.model, {}, 2, point(0, 0)},
                          MovementPhase{f.model, {}, 2, point(2, 0)},
                          MovementPhase{f.model, {}, 2, point(2, 2)},
                          MovementPhase{f.model, {}, 2, contact},
                          MovementPhase{f.model, {}, 2, supported}};
    f.rebuild(path);
    WorkBudget work(credits);
    auto result = f.smooth(work, curveSettings());
    expect(result, MovementStatus::ready);
    const auto phases = result.sequence->phases();
    require(result.report.statistics.reshapes == 1 && phases[0].end == 2
                && phases[0].candidate.request().terminal == point(0, 0)
                && phases[1].candidate.request().terminal.velocity == Vec3{.5, 0, .5}
                && phases[3].begin == 6 && phases[3].end == 8
                && phases[3].candidate.request().terminal == contact,
            "coincident positions and a support change separate eligible curve windows");
    auto limited = curveSettings();
    limited.maximumAttempts = 0;
    const auto kept = f.smooth(work, limited);
    expect(kept, MovementStatus::ready);
    require(!kept.report.changed && kept.report.statistics.attemptLimited,
            "the shared zero-attempt budget preserves all input phases");
    WorkBudget shortWork(result.report.statistics.work - 1);
    expect(f.smooth(shortWork, curveSettings()), MovementStatus::workLimit);
}
void catmullRefusals() {
    Fixture f;
    const std::array path{MovementPhase{f.model, {}, 2, point(2, 0)},
                          MovementPhase{f.model, {}, 2, point(2, 2)}};
    f.rebuild(path);
    WorkBudget work(credits);
    expect(f.smooth(work, curveSettings()), MovementStatus::unsupported);
    f.allowReshape = true;
    f.world.obstacles = {*Aabb::fromCorners({.8, -.1, -.34}, {1, .1, -.26})};
    f.rebuild(path);
    bool collided = false;
    f.world.hook = [&](const auto& candidate, auto& trajectory, auto& context) {
        const auto checked = f.world.validateBody(candidate, trajectory, context);
        collided |= checked.refusal == MovementRefusal::collision;
        return checked;
    };
    auto blocked = f.smooth(work, curveSettings());
    expect(blocked, MovementStatus::ready);
    require(collided && !blocked.report.changed && blocked.report.statistics.rejectedReshapes == 1
                && blocked.sequence->phases()[0].candidate.request().terminal == point(2, 0),
            "the actual body sweep refuses the bow and retains the straight input");

    f.world.hook = {};
    f.world.obstacles.clear();
    auto model = std::make_shared<MutableModel>(f.model);
    model->price = [](const MovementRequest& r, double original) {
        return original + ((r.initial.velocity != Vec3{} || r.terminal.velocity != Vec3{}) ? 1 : 0);
    };
    f.allowed[0] = model;
    auto priced = path;
    for (auto& phase : priced)
        phase.model = model;
    f.rebuild(priced);
    const auto costly = f.smooth(work, curveSettings());
    expect(costly, MovementStatus::ready);
    require(!costly.report.changed && costly.report.statistics.rejectedReshapes == 1
                && costly.sequence->cost() == f.input->cost(),
            "a feasible but costlier shape is rejected as a whole");
}
void preparePhysicalBend(Fixture& f) {
    f.allowReshape = true;
    f.fences = {2};
    f.world.field = {};
    f.world.obstacles = {*Aabb::fromCorners({.9, -.1, .9}, {1.1, .1, 1.1})};
    const std::array path{MovementPhase{f.model, {}, 2, point(2, 0)},
                          MovementPhase{f.model, {}, 2, point(2, 2)},
                          MovementPhase{f.model, {}, 2, point(2, 4)},
                          MovementPhase{f.model, {}, 2, point(2, 6)}};
    f.rebuild(path);
}
void executeSmoothed(Fixture& f,
                     std::unique_ptr<MovementSequence> sequence,
                     Vec3 midpoint,
                     bool ground = false) {
    WorkBudget physics(credits), executionWork(credits);
    const auto terminal = sequence->request().terminal.position;
    struct PlaneContacts final : GroundContacts {
        bool supported{};
        double plane() const noexcept override {
            return 0;
        }
        std::optional<MovementSupport> contact(Vec3 position, Vec3 velocity) const override {
            return supported && position.y == 0 && velocity.y == 0
                       ? std::optional{MovementSupport{1}}
                       : std::nullopt;
        }
        bool covers(const Aabb&) const override {
            return supported;
        }
    } contacts;
    contacts.supported = ground;
    ForceHost host(f.world,
                   contacts,
                   {1},
                   sequence->request().initial,
                   {2,
                    1000,
                    20,
                    20,
                    1e-7,
                    1e-7,
                    1e-7,
                    1 << 16,
                    ground ? ForceConstraint::support : ForceConstraint::freeSpace,
                    1e-7});
    MovementExecution execution(std::move(sequence),
                                f.world,
                                nullptr,
                                {1e-6, 1e-6, 1e-6, .125, 1 << 16},
                                {65536, 1e-7, 1e-7},
                                {57, 1},
                                executionWork,
                                f.memory);
    WorkContext actual{physics, f.memory};
    bool observedMidpoint = false;
    for (unsigned tick = 0; tick < 100 && execution.report().phase != ExecutionPhase::completed;
         ++tick) {
        const auto next = execution.propose(host.observe({1}, actual), .125);
        require(bool(next.command), "existing authority publishes the shaped motion");
        const auto receipt = host.submit(*next.command, actual);
        require(receipt.status == ExecutionReceiptStatus::applied,
                "body accepts the shaped motion");
        execution.acknowledge(receipt);
        if (execution.report().elapsed == 1) {
            require((host.snapshot().state.position - midpoint).length() < 1e-6,
                    "observed motion follows the shaped midpoint");
            observedMidpoint = true;
        }
    }
    require(observedMidpoint && execution.report().phase == ExecutionPhase::completed
                && !host.snapshot().owner
                && (host.snapshot().state.position - terminal).length() < 1e-6,
            "the owner observes arrival and releases the body");
}
void catmullPhysical(bool chainMode) {
    Fixture f;
    preparePhysicalBend(f);
    auto s = curveSettings();
    if (chainMode) {
        s.strategy.clear();
        s.chain = {std::string(smoothingAlgorithms::greedyShortcut),
                   std::string(smoothingAlgorithms::catmullRom)};
        s.maximumPasses = s.chain.size();
    }
    WorkBudget work(credits);
    auto result = f.smooth(work, s);
    expect(result, MovementStatus::ready);
    const auto phases = result.sequence->phases();
    require(phases.size() == (chainMode ? 3u : 4u)
                && result.report.statistics.completedPasses == (chainMode ? 2u : 1u)
                && result.report.statistics.reshapes == (chainMode ? 1u : 2u)
                && result.report.statistics.shortcuts == (chainMode ? 1u : 0u) && phases[1].end == 4
                && phases[1].candidate.request().terminal == point(2, 2),
            "the protected knot keeps its state and time after physical shaping");
    executeSmoothed(f, std::move(result.sequence), {.875, 0, -.125});
}
SmoothingSettings gradientSettings() {
    auto s = settings();
    s.strategy = smoothingAlgorithms::gradientDescent;
    s.gradient = SmoothingGradientSettings{1, .2, 1, 0, 1};
    return s;
}
void gradientEnergy() {
    Fixture f;
    f.allowReshape = true;
    const std::array path{MovementPhase{f.model, {}, 2, point(2, 0)},
                          MovementPhase{f.model, {}, 2, point(2, 2)}};
    f.rebuild(path);
    WorkBudget work(credits);
    auto s = gradientSettings();
    s.gradient->maximumIterations = 2;
    auto result = f.smooth(work, s);
    expect(result, MovementStatus::ready);
    const auto knot = result.sequence->phases()[0].candidate.request().terminal;
    const auto drift = knot.position - point(2, 0).position;
    const auto second = point(2, 2).position - knot.position;
    const auto energy =
        .5 * (dot(knot.position, knot.position) + dot(second, second) + dot(drift, drift));
    std::printf(
        "gradient energy=%.9f knot=(%.9f, %.9f) cost=%.9f input=%.9f reshapes=%zu rejected=%zu\n",
        energy,
        knot.position.x,
        knot.position.z,
        result.sequence->cost(),
        f.input->cost(),
        result.report.statistics.reshapes,
        result.report.statistics.rejectedReshapes);
    require((knot.position - Vec3{1.44, 0, .56}).length() < 1e-12
                && std::abs(energy - 2.7008) < 1e-12 && result.report.statistics.reshapes == 1
                && result.sequence->cost() == f.input->cost() && knot.velocity == Vec3{}
                && result.sequence->phases()[0].end == 2,
            "two gradient iterations lower the energy from four with fixed time and velocity");
    s.gradient->convergenceDistance = .6;
    const auto early = f.smooth(work, s);
    expect(early, MovementStatus::ready);
    require((early.sequence->phases()[0].candidate.request().terminal.position - Vec3{1.6, 0, .4})
                        .length()
                    < 1e-12
                && early.report.statistics.work < result.report.statistics.work,
            "the displacement threshold stops after the first iteration");
}
void gradientLimits() {
    Fixture f;
    f.allowReshape = true;
    const std::array path{MovementPhase{f.model, {}, 2, point(0, 0)},
                          MovementPhase{f.model, {}, 2, point(1, 0)},
                          MovementPhase{f.model, {}, 2, point(2, 2)}};
    f.rebuild(path);
    WorkBudget work(credits);
    auto s = gradientSettings();
    s.gradient->maximumDisplacement = .25;
    s.gradient->maximumIterations = 8;
    const auto projected = f.smooth(work, s);
    expect(projected, MovementStatus::ready);
    const auto phases = projected.sequence->phases();
    require(phases[0].candidate.request().terminal == point(0, 0) && phases[0].end == 2
                && phases[1].candidate.request().terminal == point(1, .25)
                && projected.report.statistics.attempts == 1,
            "a dwell is preserved and projection caps displacement over all iterations");
    WorkBudget shortWork(projected.report.statistics.work - 1);
    expect(f.smooth(shortWork, s), MovementStatus::workLimit);
    s.maximumAttempts = 0;
    const auto unchanged = f.smooth(work, s);
    expect(unchanged, MovementStatus::ready);
    require(!unchanged.report.changed && unchanged.report.statistics.attemptLimited,
            "the shared attempt budget still caps the physical trial");
    s.gradient->step = .25;
    expect(f.smooth(work, s), MovementStatus::invalidSettings);
    s.gradient.reset();
    expect(f.smooth(work, s), MovementStatus::invalidSettings);

    Fixture straight;
    straight.allowReshape = true;
    const auto stationary = straight.smooth(work, gradientSettings());
    expect(stationary, MovementStatus::ready);
    require(!stationary.report.changed && stationary.report.statistics.attempts == 0,
            "an equally spaced straight run gives no improving trial");
}
void gradientRefusals() {
    Fixture f;
    const std::array path{MovementPhase{f.model, {}, 2, point(2, 0)},
                          MovementPhase{f.model, {}, 2, point(2, 2)}};
    f.rebuild(path);
    WorkBudget work(credits);
    expect(f.smooth(work, gradientSettings()), MovementStatus::unsupported);
    f.allowReshape = true;
    f.world.obstacles = {*Aabb::fromCorners({.78, -.1, .34}, {.82, .1, .38})};
    f.rebuild(path);
    bool collided = false;
    f.world.hook = [&](const auto& candidate, auto& trajectory, auto& context) {
        const auto checked = f.world.validateBody(candidate, trajectory, context);
        collided |= checked.refusal == MovementRefusal::collision;
        return checked;
    };
    const auto blocked = f.smooth(work, gradientSettings());
    expect(blocked, MovementStatus::ready);
    require(collided && !blocked.report.changed && blocked.report.statistics.attempts == 1
                && blocked.report.statistics.rejectedReshapes == 1
                && blocked.sequence->phases()[0].candidate.request().terminal == point(2, 0),
            "a lower energy cannot bypass collision admission or move the original knot");
}
void gradientPhysical(bool chainMode) {
    Fixture f;
    preparePhysicalBend(f);
    auto s = gradientSettings();
    if (chainMode) {
        s.strategy.clear();
        s.chain = {std::string(smoothingAlgorithms::gradientDescent),
                   std::string(smoothingAlgorithms::catmullRom)};
        s.maximumPasses = s.chain.size();
    }
    WorkBudget work(credits);
    auto result = f.smooth(work, s);
    expect(result, MovementStatus::ready);
    const auto phases = result.sequence->phases();
    const auto knot = phases[0].candidate.request().terminal;
    require(phases.size() == 4 && result.report.statistics.completedPasses == (chainMode ? 2u : 1u)
                && result.report.statistics.reshapes == (chainMode ? 3u : 1u)
                && (knot.position - Vec3{1.6, 0, .4}).length() < 1e-12
                && (knot.velocity - (chainMode ? Vec3{.5, 0, .5} : Vec3{})).length() < 1e-12
                && phases[1].end == 4 && phases[1].candidate.request().terminal == point(2, 2),
            "gradient shifts the interior point and Catmull–Rom can shape its tangent");
    const auto midpoint = chainMode ? Vec3{.675, 0, .075} : Vec3{.8, 0, .2};
    executeSmoothed(f, std::move(result.sequence), midpoint);
}

SmoothingSettings naturalSettings() {
    auto result = settings();
    result.strategy = smoothingAlgorithms::naturalCubic;
    result.natural = SmoothingNaturalSettings{8, 1e-8};
    return result;
}
void naturalLine(Fixture& fixture, bool ground = false, Vec3 origin = {}) {
    auto initial = state(0);
    initial.position = origin;
    initial.support = ground ? std::optional{MovementSupport{1}} : std::nullopt;
    std::array<MovementPhase, 3> path;
    for (std::size_t i = 0; i < path.size(); ++i) {
        auto endpoint = initial;
        endpoint.position.x += i + 1;
        path[i] = {fixture.model, {}, 1, endpoint};
    }
    fixture.allowReshape = true;
    fixture.rebuild(path, initial);
}
void verifyNatural(const MovementSequence& sequence,
                   MovementWorld& world,
                   rgn_tests::TrackingResource& memory,
                   double error = 1e-8) {
    WorkBudget work(credits);
    std::optional<Vec3> previous;
    const auto phases = sequence.phases();
    for (std::size_t i = 0; i < phases.size(); ++i) {
        const auto& phase = phases[i];
        const auto duration = phase.candidate.request().duration;
        const auto begin =
            sampleMovement(*phase.model, phase.candidate, 0, world, 65536, work, memory);
        const auto end =
            sampleMovement(*phase.model, phase.candidate, duration, world, 65536, work, memory);
        require(begin.status == MovementStatus::ready && end.status == MovementStatus::ready,
                "actual model reference is sampleable");
        require(i != 0 || begin.sample.acceleration.length() <= error,
                "natural initial acceleration");
        require(i + 1 != phases.size() || end.sample.acceleration.length() <= error,
                "natural terminal acceleration");
        require(!previous || (begin.sample.acceleration - *previous).length() <= error,
                "actual acceleration is continuous across each unprotected join");
        previous = end.sample.acceleration;
    }
}
void naturalGeometry() {
    Fixture f;
    naturalLine(f);
    WorkBudget work(credits);
    auto result = f.smooth(work, naturalSettings());
    expect(result, MovementStatus::ready);
    require(result.report.changed && result.report.statistics.reshapes == 1,
            "one natural run accepted");
    const auto phases = result.sequence->phases();
    require(
        (phases[0].candidate.request().terminal.position - Vec3{.5, 0, 0}).length() < 1e-12
            && (phases[1].candidate.request().terminal.position - Vec3{2.5, 0, 0}).length() < 1e-12
            && (phases[0].candidate.request().terminal.velocity - Vec3{1.5, 0, 0}).length() < 1e-12
            && phases[0].candidate.request().initial == f.input->request().initial
            && result.sequence->request().terminal == f.input->request().terminal,
        "analytic three-segment rest-to-rest curve, with all protected states intact");
    auto sample =
        sampleMovement(*phases[0].model, phases[0].candidate, .5, f.world, 65536, work, f.memory);
    require(sample.status == MovementStatus::ready
                && (sample.sample.position - Vec3{.0625, 0, 0}).length() < 1e-12
                && (sample.sample.acceleration - Vec3{1.5, 0, 0}).length() < 1e-12,
            "first segment is x(t)=t^3/2, not a Catmull tangent approximation");
    verifyNatural(*result.sequence, f.world, f.memory);

    // Exact rational oracle: dense interpolation/KKT elimination using rational
    // arithmetic, independently of the production adjoints and QR projection.
    const std::array path{MovementPhase{f.model, {}, 1, point(1, 0)},
                          MovementPhase{f.model, {}, 1, point(1, 2)},
                          MovementPhase{f.model, {}, 2, point(2, 2)},
                          MovementPhase{f.model, {}, 1, point(3, 2)}};
    f.rebuild(path);
    result = f.smooth(work, naturalSettings());
    expect(result, MovementStatus::ready);
    const std::array<Vec3, 3> expected{
        {{36. / 209, 0, 78. / 209}, {881. / 836, 0, 2393. / 1254}, {2395. / 836, 0, 2611. / 1254}}};
    for (std::size_t i = 0; i < expected.size(); ++i)
        require((result.sequence->phases()[i].candidate.request().terminal.position - expected[i])
                        .length()
                    < 1e-11,
                "nonuniform minimum-deformation positions match the rational oracle");
    verifyNatural(*result.sequence, f.world, f.memory);
    auto spatial = path;
    for (auto& phase : spatial)
        phase.endpoint->position.y = phase.endpoint->position.z / 2;
    f.rebuild(spatial);
    result = f.smooth(work, naturalSettings());
    expect(result, MovementStatus::ready);
    require(result.report.changed, "the same solver operates on all three components");
    verifyNatural(*result.sequence, f.world, f.memory);
}
void naturalNumeric() {
    Fixture f;
    f.allowReshape = true;
    WorkBudget work(credits);
    const std::array single{MovementPhase{f.model, {}, 1, state(1)}};
    f.rebuild(single);
    auto result = f.smooth(work, naturalSettings());
    expect(result, MovementStatus::ready);
    require(!result.report.changed && !result.report.statistics.attempts,
            "two nodes offer no editable interior boundary, not a fake natural success");
    const std::array two{MovementPhase{f.model, {}, 1, state(1)},
                         MovementPhase{f.model, {}, 1, state(2)}};
    f.rebuild(two);
    result = f.smooth(work, naturalSettings());
    expect(result, MovementStatus::ready);
    require(!result.report.changed && result.report.statistics.rejectedReshapes == 1,
            "one free point cannot satisfy incompatible rest-to-rest natural conditions");
    const std::array stationary{MovementPhase{f.model, {}, 1, state(0)},
                                MovementPhase{f.model, {}, 1, state(0)},
                                MovementPhase{f.model, {}, 1, state(0)}};
    f.rebuild(stationary);
    result = f.smooth(work, naturalSettings());
    expect(result, MovementStatus::ready);
    require(!result.report.changed, "coincident positions with positive times remain valid");
    verifyNatural(*result.sequence, f.world, f.memory);
    naturalLine(f, false, {1e12, 0, -1e12});
    result = f.smooth(work, naturalSettings());
    expect(result, MovementStatus::ready);
    require(result.report.changed
                && result.sequence->phases()[0].candidate.request().terminal.position
                       == Vec3{1e12 + .5, 0, -1e12},
            "relative coordinates preserve the distant analytic curve");
    verifyNatural(*result.sequence, f.world, f.memory);
    auto invalid = naturalSettings();
    invalid.natural->maximumDisplacement = std::numeric_limits<double>::quiet_NaN();
    expect(f.smooth(work, invalid), MovementStatus::invalidSettings);
    invalid = naturalSettings();
    invalid.natural->maximumAccelerationError = -1;
    expect(f.smooth(work, invalid), MovementStatus::invalidSettings);
    invalid = naturalSettings();
    invalid.natural.reset();
    expect(f.smooth(work, invalid), MovementStatus::invalidSettings);

    // The sequence owner rejects a phase whose timestamp cannot advance.
    auto model = MovementBuilder()
                     .kinematics({100, 100, 100, 1e18}, MovementMetric::spatial)
                     .objective({1, 0, 0})
                     .contacts(MovementContact::endpointSupport, EndpointSupport::any)
                     .velocityTransfer(std::nullopt)
                     .controlAcceleration(std::nullopt)
                     .build({12, 9})
                     .model;
    const std::array tiny{MovementPhase{model, {}, 1e17, state(0)},
                          MovementPhase{model, {}, .5, state(0)}};
    const auto rejected =
        MovementSequenceBuilder()
            .phases(tiny)
            .checks({65536, 1e-7, 1e-7})
            .limits(caps)
            .prepare({state(0), state(0), {1}}, f.world, nullptr, {15, 2}, work, f.memory);
    require(rejected.status == MovementStatus::numericRange && !rejected.sequence,
            "under-resolved time cannot enter the smoothing input");
    auto malformed = single;
    malformed[0].endpoint->position.x = std::numeric_limits<double>::quiet_NaN();
    const auto invalidInput =
        MovementSequenceBuilder()
            .phases(malformed)
            .checks({65536, 1e-7, 1e-7})
            .limits(caps)
            .prepare({state(0), state(1), {1}}, f.world, nullptr, {15, 3}, work, f.memory);
    require(invalidInput.status == MovementStatus::invalidInput && !invalidInput.sequence,
            "nonfinite geometry is refused before smoothing");
}
void naturalPhysics() {
    for (bool ground : {false, true}) {
        Fixture f;
        f.model = MovementBuilder()
                      .kinematics({100, 100, 100, 40}, MovementMetric::spatial)
                      .objective({1, 1, 0})
                      .contacts(ground ? MovementContact::continuousSupport
                                       : MovementContact::endpointSupport,
                                ground ? EndpointSupport::required : EndpointSupport::forbidden)
                      .velocityTransfer(std::nullopt)
                      .controlAcceleration(std::nullopt)
                      .build({12, 1})
                      .model;
        require(bool(f.model), "host model built");
        f.allowed[0] = f.model;
        naturalLine(f, ground);
        if (!ground) {
            const std::array diagonal{
                MovementPhase{f.model, {}, 1, MovementState{{1, 1, -1}, {}, {}, 0}},
                MovementPhase{f.model, {}, 1, MovementState{{2, 2, -2}, {}, {}, 0}},
                MovementPhase{f.model, {}, 1, MovementState{{3, 3, -3}, {}, {}, 0}}};
            f.rebuild(diagonal);
        }
        WorkBudget work(credits);
        auto result = f.smooth(work, naturalSettings());
        expect(result, MovementStatus::ready);
        require(result.report.changed, "natural motion is prepared on ground and in volume");
        verifyNatural(*result.sequence, f.world, f.memory);
        executeSmoothed(
            f, std::move(result.sequence), ground ? Vec3{.5, 0, 0} : Vec3{.5, .5, -.5}, ground);
    }
    Fixture blocked;
    blocked.allowReshape = true;
    blocked.world.obstacles = {*Aabb::fromCorners({.9, -.1, .9}, {1.1, .1, 1.1})};
    const std::array detour{MovementPhase{blocked.model, {}, 1, point(2, 0)},
                            MovementPhase{blocked.model, {}, 1, point(2, 2)},
                            MovementPhase{blocked.model, {}, 1, point(2, 4)},
                            MovementPhase{blocked.model, {}, 1, point(4, 4)}};
    blocked.rebuild(detour);
    WorkBudget work(credits);
    const auto result = blocked.smooth(work, naturalSettings());
    expect(result, MovementStatus::ready);
    require(!result.report.changed && result.report.statistics.rejectedReshapes == 1
                && result.sequence->phases()[0].candidate.request().terminal == point(2, 0),
            "body collision in a later new cubic rolls back the earlier prepared prefix");

    Fixture opaque;
    auto model = std::make_shared<MutableModel>(opaque.model);
    opaque.model = model;
    opaque.allowed[0] = model;
    naturalLine(opaque);
    const auto unchanged = opaque.smooth(work, naturalSettings());
    expect(unchanged, MovementStatus::ready);
    require(!unchanged.report.changed && !unchanged.report.statistics.attempts,
            "opaque models without a cubic attestation are never certified by finite samples");
    Fixture priced;
    auto certified = std::make_shared<MutableModel>(priced.model);
    certified->attestCubic = true;
    certified->price = [](const MovementRequest& request, double price) {
        return price
               + (request.initial.velocity != Vec3{} || request.terminal.velocity != Vec3{} ? 1
                                                                                            : 0);
    };
    priced.model = certified;
    priced.allowed[0] = certified;
    naturalLine(priced);
    const auto costly = priced.smooth(work, naturalSettings());
    expect(costly, MovementStatus::ready);
    require(!costly.report.changed && costly.report.statistics.rejectedReshapes == 1,
            "C2 geometry cannot bypass the exact cost gate");
    Fixture invalid;
    naturalLine(invalid);
    require(invalid.registry.add("test.invalid-curve",
                                 [](SmoothingPass& pass, WorkContext&) {
                                     const std::array knots{
                                         SmoothingKnot{{.5, 0, 0}, {1.5, 0, 0}, 1},
                                         SmoothingKnot{{2.5, 0, 0}, {1.5, 0, 0}, 2}};
                                     const auto ignored = pass.reshape(knots, {-1, true});
                                     require(ignored.status == MovementStatus::invalidSettings,
                                             "constraint validation belongs to the owner");
                                     while (pass.position() < pass.phases().size()) {
                                         const auto status = pass.keep();
                                         if (status != MovementStatus::ready)
                                             return status;
                                     }
                                     return MovementStatus::ready;
                                 }),
            "register malformed curve probe");
    auto request = naturalSettings();
    request.strategy = "test.invalid-curve";
    expect(invalid.smooth(work, request), MovementStatus::invalidSettings);
}
void naturalResources() {
    Fixture f;
    naturalLine(f);
    WorkBudget work(credits);
    auto options = naturalSettings();
    std::uint64_t exactWork{};
    std::size_t peak{};
    {
        const auto baseline = f.smooth(work, options);
        expect(baseline, MovementStatus::ready);
        require(baseline.report.changed, "baseline curve accepted");
        exactWork = baseline.report.statistics.work;
        peak = baseline.report.statistics.peakScratchBytes;
    }
    const auto live = f.memory.live;
    WorkBudget exact(exactWork);
    {
        const auto result = f.smooth(exact, options);
        expect(result, MovementStatus::ready);
        require(result.report.changed && exact.used() == exactWork,
                "exact work grant is sufficient");
    }
    WorkBudget shortWork(exactWork - 1);
    expect(f.smooth(shortWork, options), MovementStatus::workLimit);
    require(f.memory.live == live && f.input->phases()[0].candidate.request().terminal == state(1),
            "budget refusal releases all temporary/output data and preserves the input");
    options.maximumScratchBytes = peak;
    {
        const auto result = f.smooth(work, options);
        expect(result, MovementStatus::ready);
        require(result.report.changed, "exact scratch ceiling is sufficient");
    }
    options.maximumScratchBytes = peak - 1;
    expect(f.smooth(work, options), MovementStatus::memoryLimit);
    options = naturalSettings();
    options.maximumOutputBytes = 0;
    expect(f.smooth(work, options), MovementStatus::memoryLimit);
    require(f.memory.live == live, "failed output publication releases solver buffers");
    options = naturalSettings();
    options.maximumAttempts = 0;
    {
        const auto result = f.smooth(work, options);
        expect(result, MovementStatus::ready);
        require(!result.report.changed && result.report.statistics.attemptLimited,
                "no implicit trial after the attempt quota is exhausted");
    }
    options = naturalSettings();
    options.natural->maximumDisplacement = .49;
    const auto capped = f.smooth(work, options);
    expect(capped, MovementStatus::ready);
    require(!capped.report.changed, "minimal correction must respect the public displacement cap");
    std::uint64_t previousWork{};
    std::size_t previousScratch{};
    for (std::size_t count : {16u, 32u}) {
        std::vector<MovementPhase> path;
        for (std::size_t i = 0; i < count; ++i)
            path.push_back({f.model, {}, 1, state(double(i + 1))});
        f.rebuild(path);
        const auto measured = f.smooth(work, naturalSettings());
        expect(measured, MovementStatus::ready);
        require(measured.report.changed, "long run remains physically admissible");
        const auto stats = measured.report.statistics;
        if (previousWork)
            require(stats.work < 3 * previousWork && stats.peakScratchBytes < 3 * previousScratch,
                    "doubling a run does not introduce quadratic work or scratch");
        std::printf("natural phases=%zu credits=%llu scratch=%zu\n",
                    count,
                    static_cast<unsigned long long>(stats.work),
                    stats.peakScratchBytes);
        previousWork = stats.work;
        previousScratch = stats.peakScratchBytes;
    }
}
void naturalComposition() {
    Fixture f;
    naturalLine(f);
    WorkBudget work(credits);
    auto options = naturalSettings();
    options.strategy.clear();
    options.chain = {std::string(smoothingAlgorithms::gradientDescent),
                     std::string(smoothingAlgorithms::naturalCubic)};
    options.maximumPasses = 2;
    options.gradient = SmoothingGradientSettings{1, .125, 1, 0, 1};
    const auto result = f.smooth(work, options);
    expect(result, MovementStatus::ready);
    require(result.report.changed && result.report.statistics.completedPasses == 2,
            "the natural pass composes with the existing gradient under one owner");
    verifyNatural(*result.sequence, f.world, f.memory);
    auto bad = options;
    bad.maximumPasses = 1;
    expect(f.smooth(work, bad), MovementStatus::invalidSettings);
    f.fences = {3};
    const std::array path{MovementPhase{f.model, {}, 1, state(1)},
                          MovementPhase{f.model, {}, 1, state(2)},
                          MovementPhase{f.model, {}, 1, state(3)},
                          MovementPhase{f.model, {}, 1, state(4)},
                          MovementPhase{f.model, {}, 1, state(5)},
                          MovementPhase{f.model, {}, 1, state(6)}};
    f.rebuild(path);
    const auto fenced = f.smooth(work, naturalSettings());
    expect(fenced, MovementStatus::ready);
    require(fenced.report.statistics.reshapes == 2 && fenced.sequence->phases()[2].end == 3
                && fenced.sequence->phases()[2].candidate.request().terminal == state(3),
            "a protected stop splits two independently natural runs without moving its state/time");
    verifyNatural(*fenced.sequence, f.world, f.memory);
    options = naturalSettings();
    options.maximumScratchBytes = 0;
    const auto before = f.memory.live;
    expect(f.smooth(work, options), MovementStatus::memoryLimit);
    require(f.memory.live == before, "composite/fence metadata does not escape on quota failure");
}

void mergeFirst(Fixture& f, unsigned& calls) {
    require(f.registry.add("host.merge-first",
                           [&](SmoothingPass& pass, WorkContext&) {
                               ++calls;
                               const auto trial = pass.shortcut(2);
                               require(trial.accepted, "first pass merges two phases");
                               while (pass.position() < pass.phases().size()) {
                                   const auto status = pass.keep();
                                   if (status != MovementStatus::ready)
                                       return status;
                               }
                               return MovementStatus::ready;
                           }),
            "register first pass");
}
void chain() {
    Fixture f;
    const std::array path{f.phases[0],
                          f.phases[1],
                          f.phases[2],
                          MovementPhase{f.model, {}, 2, state(8)},
                          MovementPhase{f.model, {}, 2, state(10)}};
    f.fences = {2};
    f.endpointQueries = &f.queries;
    f.rebuild(path);
    unsigned calls = 0;
    mergeFirst(f, calls);
    WorkBudget work(credits);
    const auto result = f.smooth(work, chainSettings());
    expect(result, MovementStatus::ready);
    const auto phases = result.sequence->phases();
    require(calls == 1 && result.report.statistics.completedPasses == 2
                && result.report.statistics.shortcuts == 2 && phases.size() == 2
                && phases.front().end == 4
                && phases.front().candidate.request().terminal == state(4)
                && result.sequence->duration() == 10 && result.sequence->cost() == 12
                && result.sequence->queryRevision() == f.queries.revision()
                && f.input->phases().size() == 5 && f.input->cost() == 15,
            "both passes improve the private sequence while preserving the original fence");
    auto outputLimited = chainSettings();
    outputLimited.maximumOutputBytes = result.report.statistics.sequence.residentBytes;
    expect(f.smooth(work, outputLimited), MovementStatus::ready);
}
void chainFailures() {
    Fixture f;
    unsigned calls = 0;
    mergeFirst(f, calls);
    auto s = chainSettings();
    s.chain.back() = "host.absent";
    const auto live = f.memory.live;
    WorkBudget work(credits);
    expect(f.smooth(work, s), MovementStatus::unsupported);
    require(calls == 0 && f.memory.live == live, "resolve every key before any pass");
    s.chain.back() = "host.refuse";
    require(f.registry.add(s.chain.back(),
                           [](SmoothingPass& pass, WorkContext&) {
                               require(pass.phases().size() == 2,
                                       "second pass receives the first private result");
                               return MovementStatus::refused;
                           }),
            "register rejecting pass");
    const auto refused = f.smooth(work, s);
    expect(refused, MovementStatus::refused);
    require(refused.report.statistics.completedPasses == 1 && !refused.report.changed
                && f.memory.live == live && f.input->phases().size() == 3,
            "late refusal discards the private result");
}
void chainResources() {
    Fixture f;
    unsigned calls = 0;
    mergeFirst(f, calls);
    auto s = chainSettings();
    s.maximumAttempts = 1;
    WorkBudget work(credits);
    const auto live = f.memory.live;
    std::size_t peak = 0;
    std::uint64_t cost = 0;
    {
        const auto bounded = f.smooth(work, s);
        expect(bounded, MovementStatus::ready);
        const auto& stats = bounded.report.statistics;
        require(stats.attempts == 1 && stats.attemptLimited && stats.completedPasses == 2
                    && bounded.sequence->phases().size() == 2,
                "the second pass cannot renew the attempt budget");
        peak = stats.peakScratchBytes;
        cost = stats.work;
    }
    WorkBudget shortWork(cost - 1);
    expect(f.smooth(shortWork, s), MovementStatus::workLimit);
    s.maximumScratchBytes = peak - 1;
    expect(f.smooth(work, s), MovementStatus::memoryLimit);
    require(f.memory.live == live && f.input->phases().size() == 3,
            "budget failures release all private sequences");
}
void composition() {
    Fixture f;
    WorkBudget work(credits);
    const auto oldCost = f.input->cost();
    auto result = f.smooth(work);
    expect(result, MovementStatus::ready);
    require(result.report.changed && result.report.statistics.shortcuts == 1
                && result.sequence->phases().size() == 1,
            "one whole eligible run is merged");
    require(oldCost == 9 && f.input->cost() == 9 && result.sequence->cost() == 7
                && result.sequence->duration() == 6,
            "distinct non-increasing objective and preserved chronology");
    require(result.report.input == SourceRevision{15, 1}
                && result.report.output == SourceRevision{17, 1}
                && result.report.permissions == SourceRevision{16, 1}
                && result.sequence->request().initial == f.input->request().initial
                && result.sequence->request().terminal == f.input->request().terminal,
            "full outer states and provenance");
    const auto& phase = result.sequence->phases().front();
    auto atMiddle =
        sampleMovement(*phase.model, phase.candidate, 2, f.world, 65536, work, f.memory);
    require(atMiddle.status == MovementStatus::ready && atMiddle.sample.velocity.x > 0,
            "removes an artificial intermediate stop, not only a point in a rendered line");
    f.fences = {1};
    auto fixed = f.smooth(work);
    expect(fixed, MovementStatus::ready);
    require(fixed.sequence->phases().size() == 2
                && fixed.sequence->phases()[0].candidate.request().terminal == state(2),
            "mandatory full junction retained");
    f.fences = {1, 2};
    auto all = f.smooth(work);
    expect(all, MovementStatus::ready);
    require(!all.report.changed && all.report.statistics.attempts == 0,
            "all mandatory means no trials");
    f.fences.clear();
    auto bounded = settings();
    bounded.maximumSpan = 2;
    auto local = f.smooth(work, bounded);
    expect(local, MovementStatus::ready);
    require(local.sequence->phases().size() == 2, "public span cap");
    bounded.maximumAttempts = 0;
    auto skipped = f.smooth(work, bounded);
    expect(skipped, MovementStatus::ready);
    require(!skipped.report.changed && skipped.report.statistics.attemptLimited
                && skipped.sequence->phases().size() == 3,
            "zero attempts explicit, complete revalidated result and limited report");
    auto emptyPermission = f.registry.prepare(*f.input,
                                              {{16, 2}, {}, {}, f.input->revision()},
                                              settings(),
                                              f.world,
                                              nullptr,
                                              {65536, 1e-7, 1e-7},
                                              caps,
                                              {17, 2},
                                              work,
                                              f.memory);
    expect(emptyPermission, MovementStatus::ready);
    require(!emptyPermission.report.changed && emptyPermission.report.statistics.attempts == 0,
            "no implicit model authorization");
    auto alternate =
        MovementBuilder(demo::dashing({100, 100, 100, 40}, {1, 1, 0})).build({12, 1}).model;
    f.phases[1].model = alternate;
    f.rebuild();
    auto mixed = f.smooth(work);
    expect(mixed, MovementStatus::ready);
    require(
        !mixed.report.changed,
        "same revisions/descriptions do not replace object identity or merge across different models");
    {
        Fixture jumps;
        auto jump = MovementBuilder(demo::jumping({100, 100, 100, 40}, {1, 1, 0}, 12, 12))
                        .build({18, 1})
                        .model;
        auto a = state(0), b = state(2), c = state(4);
        a.support = b.support = c.support = MovementSupport{1};
        const std::array<MovementPhase, 2> phases{{{jump, {}, 2, b}, {jump, {}, 2, c}}};
        auto source = MovementSequenceBuilder()
                          .phases(phases)
                          .checks({65536, 1e-7, 1e-7})
                          .limits(caps)
                          .prepare({a, c, {1}}, jumps.world, nullptr, {19, 1}, work, jumps.memory);
        require(source.status == MovementStatus::ready, "host impulse movement input");
        std::array allowed{jump};
        auto retained = jumps.registry.prepare(*source.sequence,
                                               {{16, 3}, allowed, {}, source.sequence->revision()},
                                               settings(),
                                               jumps.world,
                                               nullptr,
                                               {65536, 1e-7, 1e-7},
                                               caps,
                                               {19, 2},
                                               work,
                                               jumps.memory);
        expect(retained, MovementStatus::ready);
        require(!retained.report.changed && retained.report.statistics.attempts == 0,
                "interior impulses are structural barriers even for an authorized model");
    }
    {
        Fixture priced;
        auto wrapper = std::make_shared<MutableModel>(priced.model);
        wrapper->price = [](const auto& r, double cost) { return r.duration > 2 ? 100. : cost; };
        for (auto& p : priced.phases)
            p.model = wrapper;
        priced.allowed[0] = wrapper;
        priced.rebuild();
        auto refused = priced.smooth(work);
        expect(refused, MovementStatus::ready);
        require(!refused.report.changed && refused.report.statistics.attempts == 3
                    && refused.sequence->cost() == 9,
                "physically valid cost increases are rejected");
    }
    {
        Fixture exact;
        auto wrapper = std::make_shared<MutableModel>(exact.model);
        wrapper->price = [](const auto& r, double) {
            return r.duration > 2 ? 1. : r.initial.position.x == 0 ? .5 : std::nextafter(.5, 0.);
        };
        const std::array<MovementPhase, 2> phases{
            {{wrapper, {}, 2, state(2)}, {wrapper, {}, 2, state(4)}}};
        std::array<std::shared_ptr<const MovementModel>, 1> allowed{wrapper};
        auto source =
            MovementSequenceBuilder()
                .phases(phases)
                .checks({65536, 1e-7, 1e-7})
                .limits(caps)
                .prepare(
                    {state(0), state(4), {1}}, exact.world, nullptr, {20, 1}, work, exact.memory);
        require(source.sequence && source.sequence->cost() == 1,
                "rounded input cost equals proposed cost");
        auto result = exact.registry.prepare(*source.sequence,
                                             {{16, 4}, allowed, {}, source.sequence->revision()},
                                             settings(),
                                             exact.world,
                                             nullptr,
                                             {65536, 1e-7, 1e-7},
                                             caps,
                                             {20, 2},
                                             work,
                                             exact.memory);
        expect(result, MovementStatus::ready);
        require(!result.report.changed && result.report.statistics.attempts == 1,
                "exact comparison rejects an increase hidden by equal public rounded costs");
    }
    {
        Fixture extension;
        extension.registry.add("local-first", [](SmoothingPass& pass, WorkContext&) {
            while (pass.position() < pass.phases().size()) {
                const auto old = pass.position();
                if (pass.windowEnd() >= old + 2 && pass.attemptsRemaining()) {
                    const auto trial = pass.shortcut(old + 2);
                    if (trial.status != MovementStatus::ready)
                        return trial.status;
                }
                if (pass.position() == old) {
                    const auto kept = pass.keep();
                    if (kept != MovementStatus::ready)
                        return kept;
                }
            }
            return MovementStatus::ready;
        });
        auto s = settings();
        s.strategy = "local-first";
        auto result = extension.smooth(work, s);
        expect(result, MovementStatus::ready);
        require(result.report.changed && result.sequence->phases().size() == 2,
                "substituted strategy shares the physical compiler and safety checks");
    }
    {
        Fixture lifetime;
        auto result = lifetime.smooth(work);
        expect(result, MovementStatus::ready);
        std::weak_ptr<const MovementModel> model = lifetime.model;
        lifetime.input.reset();
        lifetime.phases = {};
        lifetime.allowed = {};
        lifetime.model.reset();
        require(!model.expired(), "output owns models independently of input and permission spans");
        const auto& phase = result.sequence->phases().front();
        require(sampleMovement(
                    *phase.model, phase.candidate, 1, lifetime.world, 65536, work, lifetime.memory)
                        .status
                    == MovementStatus::ready,
                "no input buffer lifetime escapes");
        result.sequence.reset();
        require(model.expired(), "last result releases model ownership");
    }
    {
        Fixture zero;
        const std::array<MovementPhase, 0> none;
        auto source =
            MovementSequenceBuilder().phases(none).checks({0, 0, 0}).limits({0, 0, 0}).prepare(
                {state(0), state(0), {1}}, zero.world, nullptr, {22, 1}, work, zero.memory);
        require(bool(source.sequence), "exact empty original");
        auto s = settings();
        s.maximumScratchBytes = s.maximumOutputBytes = 0;
        auto output = zero.registry.prepare(*source.sequence,
                                            {{23, 1}, {}, {}, source.sequence->revision()},
                                            s,
                                            zero.world,
                                            nullptr,
                                            {0, 0, 0},
                                            {0, 0, 0},
                                            {22, 2},
                                            work,
                                            zero.memory);
        expect(output, MovementStatus::ready);
        require(!output.report.changed && output.sequence->phases().empty()
                    && output.report.statistics.sequence.controlBytes > 0,
                "zero payload is distinct from fixed sequence control");
    }
}
void validity() {
    {
        Fixture f;
        WorkBudget work(credits);
        auto s = settings();
        s.maximumSpan = 1;
        expect(f.smooth(work, s), MovementStatus::invalidSettings);
        s = settings();
        s.strategy = "absent";
        auto missing = f.smooth(work, s);
        expect(missing, MovementStatus::unsupported);
        require(missing.report.refusal == MovementRefusal::capability,
                "unknown shortcut key explicit");
        f.fences = {0};
        expect(f.smooth(work), MovementStatus::invalidInput);
        f.fences = {2, 1};
        expect(f.smooth(work), MovementStatus::invalidInput);
        f.fences = {1, 1};
        expect(f.smooth(work), MovementStatus::invalidInput);
        f.fences = {3};
        expect(f.smooth(work), MovementStatus::invalidInput);
        f.fences.clear();
        expect(f.registry.prepare(*f.input,
                                  f.permissions(),
                                  settings(),
                                  f.world,
                                  nullptr,
                                  {65536, 1e-7, 1e-7},
                                  caps,
                                  f.input->revision(),
                                  work,
                                  f.memory),
               MovementStatus::invalidInput);
    }
    {
        Fixture f;
        WorkBudget work(credits);
        auto permission = f.permissions();
        permission.input = {99, 1};
        expect(f.registry.prepare(*f.input,
                                  permission,
                                  settings(),
                                  f.world,
                                  nullptr,
                                  {65536, 1e-7, 1e-7},
                                  caps,
                                  {17, 1},
                                  work,
                                  f.memory),
               MovementStatus::stale);
    }
    {
        Fixture f;
        WorkBudget work(credits);
        f.world.version.revision++;
        expect(f.smooth(work), MovementStatus::stale);
    }
    {
        Fixture f;
        WorkBudget work(credits);
        f.world.hook = [&](auto&, auto&, auto&) -> std::optional<MovementBodyCheck> {
            ++f.world.version.revision;
            return {};
        };
        expect(f.smooth(work), MovementStatus::stale);
    }
    {
        Fixture f;
        WorkBudget work(credits);
        f.world.hook = [](auto&, auto&, auto&) -> std::optional<MovementBodyCheck> {
            throw std::runtime_error("world callback");
        };
        expect(f.smooth(work), MovementStatus::callbackFailure);
    }
    {
        Fixture f;
        WorkBudget work(credits);
        auto mutableModel = std::make_shared<MutableModel>(f.model);
        for (auto& p : f.phases)
            p.model = mutableModel;
        f.allowed[0] = mutableModel;
        f.rebuild();
        f.world.hook = [&](auto&, auto&, auto&) -> std::optional<MovementBodyCheck> {
            ++mutableModel->version.revision;
            return {};
        };
        expect(f.smooth(work), MovementStatus::stale);
    }
    {
        Fixture f;
        WorkBudget work(credits);
        f.endpointQueries = &f.queries;
        f.rebuild();
        expect(f.registry.prepare(*f.input,
                                  f.permissions(),
                                  settings(),
                                  f.world,
                                  nullptr,
                                  {65536, 1e-7, 1e-7},
                                  caps,
                                  {17, 1},
                                  work,
                                  f.memory),
               MovementStatus::invalidInput);
        auto result = f.smooth(work);
        expect(result, MovementStatus::ready);
        require(result.sequence->queryRevision() == f.queries.revision(),
                "resolved host query dependency retained without callbacks");
        f.world.hook = [&](auto&, auto&, auto&) -> std::optional<MovementBodyCheck> {
            ++f.queries.version.revision;
            return {};
        };
        expect(f.smooth(work), MovementStatus::stale);
    }
    {
        Fixture f;
        WorkBudget work(credits);
        f.registry.add("incomplete", [](auto&, auto&) { return MovementStatus::ready; });
        auto s = settings();
        s.strategy = "incomplete";
        expect(f.smooth(work, s), MovementStatus::invalidInput);
        f.registry.add("invalid", [](auto&, auto&) { return static_cast<MovementStatus>(99); });
        s.strategy = "invalid";
        expect(f.smooth(work, s), MovementStatus::invalidInput);
        f.registry.add("bad-range", [](auto& pass, auto&) {
            static_cast<void>(pass.shortcut(pass.phases().size() + 1));
            return MovementStatus::ready;
        });
        s.strategy = "bad-range";
        expect(f.smooth(work, s), MovementStatus::invalidInput);
        require(!f.registry.add("", {})
                    && !f.registry.add(std::string(smoothingAlgorithms::greedyShortcut),
                                       [](auto&, auto&) { return MovementStatus::ready; }),
                "registry does not replace or accept invalid factories");
    }
    {
        Fixture f;
        WorkBudget work(credits);
        const auto before = f.input->cost();
        f.world.obstacles.push_back(*Aabb::fromCorners({2.9, -1, -1}, {3.1, 1, 1}));
        auto failed = f.smooth(work);
        expect(failed, MovementStatus::refused);
        require(
            failed.report.refusal == MovementRefusal::collision && !failed.report.changed
                && f.input->cost() == before,
            "final full revalidation refuses an invalid original remainder without fake unchanged success");
    }
}
void resources() {
    Fixture f;
    const auto baseline = f.memory.live;
    std::uint64_t used{};
    std::size_t count{}, peak{}, output{};
    {
        WorkBudget work(credits);
        const auto before = f.memory.allocations;
        auto result = f.smooth(work);
        expect(result, MovementStatus::ready);
        used = result.report.statistics.work;
        count = f.memory.allocations - before;
        peak = result.report.statistics.peakScratchBytes;
        output = result.report.statistics.sequence.peakRetainedBytes;
    }
    require(f.memory.live == baseline && used > 0 && count > 0,
            "output/scratch released independently of borrowed input");
    for (std::uint64_t cap = 0; cap < used; ++cap) {
        WorkBudget work(cap);
        expect(f.smooth(work), MovementStatus::workLimit);
        require(work.used() <= cap && f.memory.live == baseline,
                "exact grants not renewed, no leak");
    }
    {
        WorkBudget exact(used);
        auto result = f.smooth(exact);
        expect(result, MovementStatus::ready);
    }
    for (std::size_t allocation = 0; allocation < count; ++allocation) {
        WorkBudget work(credits);
        f.memory.successfulLimit = f.memory.allocations + allocation;
        {
            auto result = f.smooth(work);
            expect(result, MovementStatus::allocationFailure);
        }
        require(f.memory.live == baseline, "every PMR allocation failure unwinds");
        f.memory.successfulLimit = std::numeric_limits<std::size_t>::max();
    }
    WorkBudget work(credits);
    auto s = settings();
    s.maximumScratchBytes = peak;
    {
        auto result = f.smooth(work, s);
        expect(result, MovementStatus::ready);
    }
    --s.maximumScratchBytes;
    expect(f.smooth(work, s), MovementStatus::memoryLimit);
    s = settings();
    s.maximumOutputBytes = output;
    {
        auto result = f.smooth(work, s);
        expect(result, MovementStatus::ready);
    }
    --s.maximumOutputBytes;
    expect(f.smooth(work, s), MovementStatus::memoryLimit);
    s = settings();
    s.maximumModels = 0;
    expect(f.smooth(work, s), MovementStatus::phaseLimit);
    f.fences = {1};
    s = settings();
    s.maximumFixedJunctions = 0;
    expect(f.smooth(work, s), MovementStatus::phaseLimit);
    f.fences.clear();
    f.registry.add("ignored-work", [](auto&, auto& c) {
        static_cast<void>(c.work.consume(c.work.limit()));
        return MovementStatus::ready;
    });
    s = settings();
    s.strategy = "ignored-work";
    WorkBudget enough(1000);
    expect(f.smooth(enough, s), MovementStatus::workLimit);
    f.registry.add("ignored-memory", [](auto&, auto& c) {
        try {
            static_cast<void>(c.memory.allocate(1 << 20));
        } catch (const std::bad_alloc&) {}
        return MovementStatus::ready;
    });
    s.strategy = "ignored-memory";
    expect(f.smooth(work, s), MovementStatus::memoryLimit);
    f.registry.add("recursive", [&](auto&, auto& c) {
        static_cast<void>(f.registry.prepare(*f.input,
                                             f.permissions(),
                                             settings(),
                                             f.world,
                                             nullptr,
                                             {65536, 1e-7, 1e-7},
                                             caps,
                                             {17, 2},
                                             c.work,
                                             c.memory));
        return MovementStatus::ready;
    });
    s.strategy = "recursive";
    expect(f.smooth(work, s), MovementStatus::invalidInput);
    f.registry.add("mutate", [&](auto&, auto&) {
        static_cast<void>(f.registry.add("nested", {}));
        return MovementStatus::ready;
    });
    s.strategy = "mutate";
    expect(f.smooth(work, s), MovementStatus::invalidInput);
    require(f.memory.live == baseline, "extension faults retain nothing");
}
NavigationSettings values() {
    return {std::string(searchAlgorithms::aStar),
            {512, 512, 1 << 23},
            {1 << 18, 1e-7, 1e-7},
            {128, 1 << 20, 1 << 20},
            {1e-6, 1e-6, 1e-6, .125, 1 << 18},
            1 << 20,
            {},
            {},
            settings()};
}
NavigationConfiguration resolve(const NavigationSettings& values) {
    auto result = NavigationConfigurationBuilder()
                      .common(values, {30, 1})
                      .requestPolicy({})
                      .resolve({31, 1}, 128);
    require(bool(result.configuration), "common configuration");
    return std::move(*result.configuration);
}
void configuration() {
    Fixture f;
    WorkBudget work(credits);
    auto common = values();
    NavigationOverrides profile, request;
    profile.smoothing = settings();
    profile.smoothing->maximumSpan = 2;
    request.smoothing = settings();
    request.smoothing->maximumAttempts = 0;
    NavigationOverridePolicy policy{};
    policy.smoothing = true;
    auto builder = NavigationConfigurationBuilder()
                       .common(common, {30, 1})
                       .profile(profile, {32, 1})
                       .requestPolicy(policy);
    auto result = builder.resolve({33, 1}, 128);
    require(result.configuration
                && result.configuration->origins().smoothing == ConfigurationOrigin::profile,
            "profile origin");
    auto c = *result.configuration;
    auto next = builder.request(request, {34, 1}).resolve({35, 1}, 128);
    require(next.configuration
                && next.configuration->origins().smoothing == ConfigurationOrigin::request,
            "request origin");
    profile.smoothing->strategy = "changed";
    require(c.values().smoothing->strategy == smoothingAlgorithms::greedyShortcut,
            "owned immutable strings/values");
    require(builder.requestPolicy({}).resolve({36, 1}, 128).status
                == ConfigurationStatus::forbiddenOverride,
            "request permissions explicit");
    auto restricted =
        NavigationConfigurationBuilder().base(c).requestPolicy({}).resolve({37, 1}, 128);
    require(bool(restricted.configuration), "restrict base permission");
    require(NavigationConfigurationBuilder()
                    .base(*restricted.configuration)
                    .requestPolicy(policy)
                    .resolve({38, 1}, 128)
                    .status
                == ConfigurationStatus::forbiddenOverride,
            "no base escalation");
    common.smoothing->maximumSpan = 1;
    require(builder.requestPolicy(policy).resolve({39, 1}, 128).status
                == ConfigurationStatus::invalidSettings,
            "invalid masked layer rejected");
    common = values();
    common.smoothing->strategy = std::string(129, 'x');
    require(builder.resolve({40, 1}, 128).status == ConfigurationStatus::keyLimit,
            "smoothing key cap shared with resolver");
    NavigationBuilder root;
    expect(root.smooth(f.registry, *f.input, f.permissions(), nullptr, {41, 1}, work, f.memory),
           MovementStatus::invalidSettings);
    root.body({1}, f.world).configuration(c);
    auto a = root.smooth(f.registry, *f.input, f.permissions(), nullptr, {41, 2}, work, f.memory);
    expect(a, MovementStatus::ready);
    require(a.report.configuration == SourceRevision{33, 1} && a.sequence->phases().size() == 2,
            "root consumes profile snapshot");
    NavigationBuilder other;
    other.body({1}, f.world).configuration(*next.configuration);
    auto b = other.smooth(f.registry, *f.input, f.permissions(), nullptr, {41, 3}, work, f.memory);
    expect(b, MovementStatus::ready);
    require(!b.report.changed && b.report.statistics.attemptLimited
                && b.sequence->phases().size() == 3,
            "interleaved roots isolate settings without registry history");
    auto recursive = values();
    recursive.smoothing->strategy = "root-reentry";
    auto config = resolve(recursive);
    root.configuration(config);
    f.registry.add("root-reentry", [&](auto&, auto& ctx) {
        static_cast<void>(root.smooth(
            f.registry, *f.input, f.permissions(), nullptr, {41, 5}, ctx.work, ctx.memory));
        return MovementStatus::ready;
    });
    expect(root.smooth(f.registry, *f.input, f.permissions(), nullptr, {41, 4}, work, f.memory),
           MovementStatus::invalidInput);
}
void chainConfiguration() {
    auto common = values();
    common.smoothing = chainSettings();
    NavigationOverrides profile;
    profile.smoothing = chainSettings();
    std::reverse(profile.smoothing->chain.begin(), profile.smoothing->chain.end());
    auto builder = NavigationConfigurationBuilder().common(common, {30, 1}).requestPolicy({});
    auto result = builder.resolve({31, 1}, 128);
    require(result.configuration
                && result.configuration->values().smoothing->chain == common.smoothing->chain,
            "common chain is owned in order");
    builder.profile(profile, {32, 1});
    result = builder.resolve({33, 1}, 128);
    require(result.configuration
                && result.configuration->origins().smoothing == ConfigurationOrigin::profile
                && result.configuration->values().smoothing->chain == profile.smoothing->chain,
            "profile replaces the whole ordered chain");
    profile.smoothing->chain.back() = std::string(129, 'x');
    require(result.configuration->values().smoothing->chain.back() == "host.merge-first"
                && builder.resolve({34, 1}, 128).status == ConfigurationStatus::keyLimit,
            "every stage key is capped and the resolved order is immutable");
    profile.smoothing->chain.back() = "host.merge-first";
    profile.smoothing->maximumPasses = 1;
    require(builder.resolve({35, 1}, 128).status == ConfigurationStatus::invalidSettings,
            "the explicit pass cap is validated");
    profile.smoothing->maximumPasses = 2;
    profile.smoothing->strategy = smoothingAlgorithms::greedyShortcut;
    require(builder.resolve({36, 1}, 128).status == ConfigurationStatus::invalidSettings,
            "mixed singular and chain selections are ambiguous");
}
struct IntegrationMetrics {
    std::uint64_t steps{}, work{}, attempts{}, removed{};
    std::size_t peakBytes{};
};
IntegrationMetrics integration(bool owner = false) {
    IntegrationMetrics metrics;
    for (const bool flight : {false, true})
        for (const bool blocked : {false, true}) {
            rgn_tests::TrackingResource memory;
            WorkBudget setup(credits), planning(credits), smoothing(credits),
                executionWork(credits), physics(credits);
            SceneWorld world{{{1}, {50, 1}, {0, -10, 0}, {.1, .1, .1}, true, 0, 20},
                             flight ? std::vector<Platform>{}
                                    : std::vector<Platform>{{0, 8, 0, 8}}};
            const auto obstacle = *Aabb::fromCorners({3, -.5, 0}, {5, 5, 4});
            if (blocked)
                world.physics.obstacles.push_back(obstacle);
            world.domain = Aabb::fromCorners({0, -1, 0}, {8, 8, 8});
            const MovementState initial{{1, flight ? 2. : 0., 1},
                                        {},
                                        flight ? std::nullopt : std::optional{MovementSupport{1}},
                                        0};
            const MovementState terminal{{7, flight ? 2. : 0., 1}, {}, initial.support, 0};
            auto model = MovementBuilder(flight ? demo::flying({8, 40, 100, 40}, {1, 1, 0}, 100)
                                                : demo::walking({8, 40, 100, 40}, {1, 1, 0}))
                             .build({51, 1})
                             .model;
            const std::array<double, 1> times{2};
            std::array<MovementChoice, 1> choices{{{model, flight ? 5. : 2.5, times}}};
            std::array<std::shared_ptr<const MovementModel>, 1> allowed{model};
            const std::array<VolumeMovementVariant, 1> variants{{{{}, 0}}};
            auto config = resolve(values());
            SearchRegistry search;
            NavigationBuilder root;
            root.body({1}, world).configuration(config).search(search).movements(choices);
            std::unique_ptr<GroundMesh> mesh;
            std::unique_ptr<Volume> volume;
            if (flight) {
                rgn_tests::BoxVolumeGeometry geometry;
                if (blocked)
                    geometry.solids.push_back(obstacle);
                auto result = SparseVolumeBuilder().build(
                    geometry,
                    {*Aabb::fromCorners({0, 0, 0}, {8, 8, 8}), {}, {52, 1}},
                    VolumeSettings(2),
                    {1 << 20, 1 << 22, 1024},
                    setup,
                    memory);
                require(bool(result.volume), "native Volume");
                volume = std::move(result.volume);
                root.volume(*volume, variants, {1 << 20, 1 << 20, 1024});
            } else {
                // SceneWorld's contact plane is the body's reference position.
                // Recast consumes the support surface at the bottom of that body.
                const auto floorHeight = world.plane() - world.physics.shape.bottomOffset();
                const std::array<Triangle, 2> floor{
                    {{{0, floorHeight, 0}, {0, floorHeight, 8}, {8, floorHeight, 8}},
                     {{0, floorHeight, 0}, {8, floorHeight, 8}, {8, floorHeight, 0}}}};
                auto result =
                    RecastGroundBuilder().build({floor,
                                                 {{}, GroundUpAxis::positiveY},
                                                 *Aabb::fromCorners({-1, -1, -1}, {9, 3, 9}),
                                                 {53, 1}},
                                                {.5, .25, 1, .2, .5, 45, 1.3F, 12, 0, 0, 6, .0001},
                                                {1 << 22, 1 << 20, 1024},
                                                setup,
                                                memory);
                require(bool(result.mesh), "native Ground");
                mesh = std::move(result.mesh);
                root.ground(*mesh, world, {1, 1}, {512, 1 << 20});
            }
            auto built = root.build(initial, terminal, {54, 1}, planning, memory);
            require(bool(built.plan), "common static builder");
            for (unsigned slice = 0;
                 slice < 1000 && built.plan->report().phase == NavigationPhase::planning;
                 ++slice)
                built.plan->advance(64);
            const auto before = built.plan->report();
            if (before.phase != NavigationPhase::ready)
                std::fprintf(
                    stderr,
                    "native flight=%d blocked=%d phase=%d issue=%d search=%d movement=%d\n",
                    flight,
                    blocked,
                    int(before.phase),
                    int(before.problem.issue),
                    int(before.search.status),
                    int(before.problem.movement));
            require(before.phase == NavigationPhase::ready, "native route found and prepared");
            auto original =
                owner ? std::unique_ptr<MovementSequence>{} : built.plan->takeSequence();
            const auto* input = owner ? built.plan->prepared() : original.get();
            require(input && input->phases().size() > 1,
                    "real finite source produced multiple movement phases");
            const auto originalCount = input->phases().size();
            const auto originalCost = input->cost();
            const auto originalRevision = input->revision();
            SmoothingPreparation result;
            {
                SmoothingRegistry registry;
                if (owner) {
                    const auto applied = built.plan->smooth(
                        registry, {{55, 1}, allowed, {}, input->revision()}, {56, 1}, smoothing);
                    require(applied.accepted() && applied.problem.issue == NavigationIssue::none,
                            "native owner publishes prepared transformation");
                    result.report = applied.report;
                } else
                    result = root.smooth(registry,
                                         *original,
                                         {{55, 1}, allowed, {}, original->revision()},
                                         nullptr,
                                         {56, 1},
                                         smoothing,
                                         memory);
            }
            const auto* output = owner ? built.plan->prepared() : result.sequence.get();
            require(result.report.status == MovementStatus::ready && output,
                    "native complete output");
            require(output->cost() <= originalCost && output->phases().size() <= originalCount,
                    "real prepared objective/count monotonicity");
            if (!blocked)
                require(result.report.changed && output->phases().size() == 1,
                        "open native route loses intermediate stops");
            else
                require(output->phases().size() > 1 && result.report.statistics.attempts > 0,
                        "whole-body obstacle shortcut refused");
            require(built.plan->report().search.cost == before.search.cost
                        && built.plan->report().search.pathSize == before.search.pathSize
                        && originalRevision == SourceRevision{54, 1}
                        && output->revision() == SourceRevision{56, 1},
                    "search identity/report unchanged for a different physical proposal");
            metrics.attempts += result.report.statistics.attempts;
            metrics.removed += originalCount - output->phases().size();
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
                            1 << 18,
                            flight ? ForceConstraint::freeSpace : ForceConstraint::support,
                            1e-7}};
            WorkContext actual{physics, memory};
            auto executor = owner ? built.plan->execution({57, 1})
                                  : std::optional<MovementExecution>(std::in_place,
                                                                     std::move(result.sequence),
                                                                     world,
                                                                     nullptr,
                                                                     config.values().execution,
                                                                     config.values().checks,
                                                                     SourceRevision{57, 1},
                                                                     executionWork,
                                                                     memory);
            require(bool(executor), "existing authority receives native output");
            for (unsigned tick = 0;
                 tick < 1024 && executor->report().phase != ExecutionPhase::completed;
                 ++tick) {
                auto command = executor->propose(host.observe({1}, actual), .125);
                require(bool(command.command), "smoothed sequence command");
                auto receipt = host.submit(*command.command, actual);
                if (receipt.status != ExecutionReceiptStatus::applied)
                    std::fprintf(
                        stderr,
                        "force flight=%d blocked=%d tick=%u kind=%d issue=%d movement=%d refusal=%d phases=%zu time=%.17g\n",
                        flight,
                        blocked,
                        tick,
                        int(command.command->kind()),
                        int(receipt.problem.issue),
                        int(receipt.problem.movement),
                        int(receipt.problem.refusal),
                        originalCount,
                        executor->report().elapsed);
                require(receipt.status == ExecutionReceiptStatus::applied,
                        "independent physical force integration");
                executor->acknowledge(receipt);
                if (tick == 0 && !owner) {
                    const auto observation = host.snapshot();
                    SmoothingRegistry registry;
                    WorkBudget alternateWork(credits);
                    auto alternative = root.smooth(registry,
                                                   *original,
                                                   {{55, 2}, allowed, {}, original->revision()},
                                                   nullptr,
                                                   {56, 2},
                                                   alternateWork,
                                                   memory);
                    expect(alternative, MovementStatus::ready);
                    require(host.snapshot().state == observation.state
                                && host.snapshot().owner == observation.owner,
                            "smoothing has no effects on current authority");
                    MovementExecution other(std::move(alternative.sequence),
                                            world,
                                            nullptr,
                                            config.values().execution,
                                            config.values().checks,
                                            {57, 2},
                                            alternateWork,
                                            memory);
                    require(!other.propose(observation, .125).command
                                && host.snapshot().owner == SourceRevision{57, 1},
                            "new proposal cannot claim an already owned body");
                }
            }
            require(executor->report().phase == ExecutionPhase::completed && !host.snapshot().owner,
                    "observed arrival releases sole authority");
            require((host.snapshot().state.position - terminal.position).length() < 1e-6
                        && host.snapshot().state.velocity.length() < 1e-6,
                    "actual full terminal state without snapping");
            metrics.steps += host.physicsSteps;
            metrics.work += planning.used() + smoothing.used() + executionWork.used();
            metrics.peakBytes = std::max(metrics.peakBytes, memory.peak);
        }
    return metrics;
}
void adaptiveSplineGeometry() {
    Fixture fixture;
    fixture.allowReshape = true;
    const std::array path{MovementPhase{fixture.model, {}, 2, point(2, 0)},
                          MovementPhase{fixture.model, {}, 2, point(2, 2)},
                          MovementPhase{fixture.model, {}, 2, point(5, 4)}};
    fixture.rebuild(path);
    auto options = settings();
    options.strategy = smoothingAlgorithms::cubicBSpline;
    WorkBudget work(credits);
    const auto result = fixture.smooth(work, options);
    expect(result, MovementStatus::ready);
    const auto phases = result.sequence->phases();
    const auto& knot = phases.front().candidate.request().terminal;
    require(result.report.changed && result.report.statistics.reshapes == 1 && phases.size() == 3
                && (knot.position - Vec3{5. / 3, 0, 1. / 3}).length() < 1e-12
                && knot.velocity == Vec3{.5, 0, .5} && phases.front().end == 2
                && result.sequence->request().initial == fixture.input->request().initial
                && result.sequence->request().terminal == fixture.input->request().terminal,
            "uniform cubic basis and endpoints");
    const auto sample = sampleMovement(
        *phases[1].model, phases[1].candidate, 1, fixture.world, 65536, work, fixture.memory);
    require(sample.status == MovementStatus::ready
                && (sample.sample.position - Vec3{97. / 48, 0, 50. / 48}).length() < 1e-12,
            "the interior realizes the cubic B-spline midpoint");
}

void adaptiveCost() {
    Fixture fixture;
    auto model = std::make_shared<MutableModel>(fixture.model);
    model->price = [](const MovementRequest& request, double) {
        return request.duration == 4 ? 1 : request.duration == 6 ? 7 : 4;
    };
    fixture.allowed[0] = model;
    for (auto& phase : fixture.phases)
        phase.model = model;
    fixture.rebuild();
    WorkBudget work(credits);
    const auto greedy = fixture.smooth(work);
    expect(greedy, MovementStatus::ready);
    require(greedy.sequence->cost() == 7 && greedy.sequence->phases().size() == 1,
            "the farthest feasible shortcut is not the least expensive");
    auto options = settings();
    options.strategy = smoothingAlgorithms::adaptiveOptimal;
    const auto optimal = fixture.smooth(work, options);
    expect(optimal, MovementStatus::ready);
    require(optimal.sequence->cost() == 5 && optimal.sequence->phases().size() == 2
                && optimal.report.statistics.attempts == 2,
            "optimal compares shortcut and unchanged suffix prices");
    options.maximumAttempts = 1;
    const auto limited = fixture.smooth(work, options);
    expect(limited, MovementStatus::ready);
    require(limited.sequence->cost() == 7 && limited.report.statistics.attempts == 1,
            "only eligible trials within the attempt cap can win");
}

void adaptiveChoices() {
    Fixture fixture;
    fixture.allowReshape = true;
    fixture.fences = {2};
    const std::array path{MovementPhase{fixture.model, {}, 2, point(2, 0)},
                          MovementPhase{fixture.model, {}, 2, point(4, 0)},
                          MovementPhase{fixture.model, {}, 2, point(4, 2)},
                          MovementPhase{fixture.model, {}, 2, point(6, 2)}};
    fixture.rebuild(path);
    auto options = settings();
    options.strategy = smoothingAlgorithms::adaptiveBalanced;
    WorkBudget work(credits);
    const auto balanced = fixture.smooth(work, options);
    expect(balanced, MovementStatus::ready);
    require(balanced.report.statistics.shortcuts == 1 && balanced.report.statistics.reshapes == 1
                && balanced.sequence->phases().front().candidate.request().terminal == point(4, 0),
            "balanced chooses compact straight sections, curved turns and keeps the fence");

    fixture.fences.clear();
    naturalLine(fixture);
    options = naturalSettings();
    options.strategy = smoothingAlgorithms::adaptiveComfort;
    const auto comfortable = fixture.smooth(work, options);
    expect(comfortable, MovementStatus::ready);
    require(comfortable.report.statistics.reshapes == 1, "comfort selects configured natural fit");
    verifyNatural(*comfortable.sequence, fixture.world, fixture.memory);
}

void adaptiveProtection() {
    Fixture fixture;
    const std::array path{MovementPhase{fixture.model, {}, 2, point(2, 0)},
                          MovementPhase{fixture.model, {}, 2, point(2, 2)}};
    fixture.world.obstacles = {*Aabb::fromCorners({1.52, -.1, .40}, {1.58, .1, .46})};
    fixture.rebuild(path);
    auto options = settings();
    options.strategy = smoothingAlgorithms::adaptiveComfort;
    WorkBudget work(credits);
    const auto protectedPath = fixture.smooth(work, options);
    expect(protectedPath, MovementStatus::ready);
    require(!protectedPath.report.changed && protectedPath.report.statistics.attempts == 0,
            "comfort respects absent reshape consent");
    fixture.allowReshape = true;
    const auto obstructed = fixture.smooth(work, options);
    expect(obstructed, MovementStatus::ready);
    require(!obstructed.report.changed && obstructed.report.statistics.rejectedReshapes == 1
                && obstructed.sequence->phases().front().candidate.request().terminal
                       == point(2, 0),
            "an inadmissible rounded corner keeps the validated route");
}

void adaptiveResourcesAndComposition() {
    Fixture fixture;
    auto options = settings();
    options.strategy.clear();
    options.chain = {std::string(smoothingAlgorithms::adaptiveOptimal),
                     std::string(smoothingAlgorithms::adaptiveComfort)};
    options.maximumPasses = options.chain.size();
    WorkBudget work(credits);
    const auto result = fixture.smooth(work, options);
    expect(result, MovementStatus::ready);
    require(result.report.changed && result.report.statistics.completedPasses == 2
                && result.sequence->phases().size() == 1,
            "automatic policies compose through the existing sequence owner");
    const auto live = fixture.memory.live;
    WorkBudget insufficient(result.report.statistics.work - 1);
    expect(fixture.smooth(insufficient, options), MovementStatus::workLimit);
    require(fixture.memory.live == live && fixture.input->phases().size() == 3,
            "a failed chain releases all new storage and retains the input");
}

struct FunnelMesh final : GroundMesh {
    std::array<Vec3, 8> points{
        {{0, 0, 0}, {2, 0, 0}, {2, 0, 2}, {0, 0, 2}, {4, 0, 0}, {4, 0, 2}, {4, 0, 4}, {2, 0, 4}}};
    std::array<GroundCorner, 12> edges{{{0, {}},
                                        {1, 1},
                                        {2, {}},
                                        {3, {}},
                                        {1, {}},
                                        {4, {}},
                                        {5, 2},
                                        {2, 0},
                                        {2, 1},
                                        {5, {}},
                                        {6, {}},
                                        {7, {}}}};
    std::array<GroundPolygon, 3> cells{{{0, 4, {1, 0, 1}}, {4, 4, {3, 0, 1}}, {8, 4, {3, 0, 3}}}};
    GroundFrame coordinates{{}, GroundUpAxis::positiveY};
    SourceRevision version{19, 1};
    std::span<const Vec3> vertices() const noexcept override {
        return points;
    }
    std::span<const GroundPolygon> polygons() const noexcept override {
        return cells;
    }
    std::span<const GroundCorner> corners() const noexcept override {
        return edges;
    }
    GroundFrame frame() const noexcept override {
        return coordinates;
    }
    GroundSettings settings() const noexcept override {
        return {.25, .25, 1, .2, .5, 45, 1, 16, 0, 0, 6, 1e-7};
    }
    SourceRevision revision() const noexcept override {
        return version;
    }
};

SmoothingSettings funnelSettings() {
    auto options = settings();
    options.strategy = smoothingAlgorithms::groundFunnel;
    return options;
}

MovementState floorPoint(double x, double z) {
    auto result = point(x, z);
    result.support = MovementSupport{1};
    return result;
}

void funnelPath(Fixture& fixture, FunnelMesh& mesh, bool reverse = false) {
    fixture.ground = GroundCorridorSurface{&mesh, .25};
    fixture.allowReshape = true;
    std::array nodes{floorPoint(.5, 1), floorPoint(3, 1), floorPoint(3, 3.5), floorPoint(3.5, 3.5)};
    if (reverse)
        std::reverse(nodes.begin(), nodes.end());
    const std::array phases{MovementPhase{fixture.model, {}, 2, nodes[1]},
                            MovementPhase{fixture.model, {}, 2, nodes[2]},
                            MovementPhase{fixture.model, {}, 2, nodes[3]}};
    fixture.rebuild(phases, nodes[0]);
}

void funnelGeometry() {
    FunnelMesh mesh;
    Fixture fixture;
    for (const bool reverse : {false, true}) {
        funnelPath(fixture, mesh, reverse);
        WorkBudget work(credits);
        const auto result = fixture.smooth(work, funnelSettings());
        expect(result, MovementStatus::ready);
        require(result.report.changed && result.sequence->phases().size() == 2
                    && result.sequence->phases().front().candidate.request().terminal
                           == floorPoint(2, 2)
                    && result.sequence->request().initial == fixture.input->request().initial
                    && result.sequence->request().terminal == fixture.input->request().terminal
                    && result.sequence->duration() == fixture.input->duration(),
                "ordered portals pull both directions around the concave corner");
    }
    const std::array line{MovementPhase{fixture.model, {}, 2, floorPoint(1.25, 1)},
                          MovementPhase{fixture.model, {}, 2, floorPoint(3.5, 1)}};
    fixture.rebuild(line, floorPoint(.5, 1));
    WorkBudget work(credits);
    const auto straight = fixture.smooth(work, funnelSettings());
    expect(straight, MovementStatus::ready);
    require(straight.report.changed && straight.sequence->phases().size() == 1,
            "aligned portals emit no intermediate node");
}

void funnelCoverage() {
    FunnelMesh mesh;
    Fixture fixture;
    funnelPath(fixture, mesh);
    WorkBudget work(credits);
    mesh.edges[8].neighbor.reset();
    auto refused = fixture.smooth(work, funnelSettings());
    expect(refused, MovementStatus::ready);
    require(!refused.report.changed && refused.report.statistics.attempts == 0,
            "a missing reciprocal portal leaves the input alone");
    mesh.edges[8].neighbor = 1;
    mesh.points[6].y = .25;
    refused = fixture.smooth(work, funnelSettings());
    expect(refused, MovementStatus::ready);
    require(!refused.report.changed && refused.report.statistics.attempts == 0,
            "a surface-height change does not invent a planar corridor");
    fixture.ground.reset();
    expect(fixture.smooth(work, funnelSettings()), MovementStatus::unsupported);
}

void funnelPhysics() {
    FunnelMesh mesh;
    Fixture fixture;
    // Here the current trajectory clears the box, but the model's body
    // intersects it at the shortest geometric corner.
    fixture.world.obstacles = {*Aabb::fromCorners({1.84, -.1, 1.84}, {2.02, .1, 2.02})};
    funnelPath(fixture, mesh);
    WorkBudget work(credits);
    const auto blocked = fixture.smooth(work, funnelSettings());
    expect(blocked, MovementStatus::ready);
    require(!blocked.report.changed && blocked.report.statistics.rejectedReshapes == 1,
            "a collision between knots rejects the funnel without replacing the path");
    fixture.world.obstacles.clear();
    auto opaque = std::make_shared<MutableModel>(fixture.model);
    fixture.model = opaque;
    fixture.allowed[0] = opaque;
    funnelPath(fixture, mesh);
    const auto uncertified = fixture.smooth(work, funnelSettings());
    expect(uncertified, MovementStatus::ready);
    require(!uncertified.report.changed && uncertified.report.statistics.rejectedReshapes == 1,
            "the realized trajectory must attest its straight reference");
}

void funnelComposition() {
    FunnelMesh mesh;
    Fixture fixture;
    funnelPath(fixture, mesh);
    fixture.fences = {1};
    auto options = funnelSettings();
    options.strategy.clear();
    options.chain = {std::string(smoothingAlgorithms::groundFunnel),
                     std::string(smoothingAlgorithms::greedyShortcut)};
    options.maximumPasses = 2;
    WorkBudget work(credits);
    const auto result = fixture.smooth(work, options);
    expect(result, MovementStatus::ready);
    require(result.report.statistics.completedPasses == 2
                && result.sequence->phases().front().candidate.request().terminal
                       == floorPoint(3, 1),
            "chain preserves a protected stop through compaction");
}

void funnelResources() {
    FunnelMesh mesh;
    Fixture fixture;
    funnelPath(fixture, mesh);
    std::uint64_t needed{};
    {
        WorkBudget work(credits);
        const auto result = fixture.smooth(work, funnelSettings());
        expect(result, MovementStatus::ready);
        needed = work.used();
    }
    const auto live = fixture.memory.live;
    WorkBudget work(needed - 1);
    expect(fixture.smooth(work, funnelSettings()), MovementStatus::workLimit);
    require(fixture.memory.live == live && fixture.input->phases().size() == 3,
            "quota refusal keeps the old candidate and releases corridor scratch");
}
}
int main(int argc, char** argv) {
    try {
        if (argc == 3
            && (std::string_view(argv[1]) == "profile"
                || std::string_view(argv[1]) == "profile-owners")) {
            std::size_t repetitions{};
            std::string_view text = argv[2];
            const auto value = std::from_chars(text.data(), text.data() + text.size(), repetitions);
            if (value.ec != std::errc{} || value.ptr != text.data() + text.size() || !repetitions
                || repetitions > 1000000)
                return 2;
            IntegrationMetrics total;
            for (std::size_t i = 0; i < repetitions; ++i) {
                const auto m = integration(std::string_view(argv[1]) == "profile-owners");
                total.steps += m.steps;
                total.work += m.work;
                total.attempts += m.attempts;
                total.removed += m.removed;
                total.peakBytes = std::max(total.peakBytes, m.peakBytes);
            }
            std::printf("sets=%zu steps=%llu work=%llu attempts=%llu removed=%llu peak_pmr=%zu\n",
                        repetitions,
                        static_cast<unsigned long long>(total.steps),
                        static_cast<unsigned long long>(total.work),
                        static_cast<unsigned long long>(total.attempts),
                        static_cast<unsigned long long>(total.removed),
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
            configuration();
        else if (category == "chain")
            chain();
        else if (category == "chain-failures")
            chainFailures();
        else if (category == "chain-resources")
            chainResources();
        else if (category == "chain-configuration")
            chainConfiguration();
        else if (category == "catmull-geometry")
            catmullGeometry();
        else if (category == "catmull-degenerate")
            catmullDegenerate();
        else if (category == "catmull-refusals")
            catmullRefusals();
        else if (category == "catmull-physical")
            catmullPhysical(false);
        else if (category == "catmull-chain")
            catmullPhysical(true);
        else if (category == "natural-geometry")
            naturalGeometry();
        else if (category == "natural-numeric")
            naturalNumeric();
        else if (category == "natural-physics")
            naturalPhysics();
        else if (category == "natural-resources")
            naturalResources();
        else if (category == "natural-composition")
            naturalComposition();
        else if (category == "adaptive-geometry")
            adaptiveSplineGeometry();
        else if (category == "adaptive-cost")
            adaptiveCost();
        else if (category == "adaptive-choices")
            adaptiveChoices();
        else if (category == "adaptive-protection")
            adaptiveProtection();
        else if (category == "adaptive-resources")
            adaptiveResourcesAndComposition();
        else if (category == "funnel-geometry")
            funnelGeometry();
        else if (category == "funnel-coverage")
            funnelCoverage();
        else if (category == "funnel-physics")
            funnelPhysics();
        else if (category == "funnel-composition")
            funnelComposition();
        else if (category == "funnel-resources")
            funnelResources();
        else if (category == "gradient-energy")
            gradientEnergy();
        else if (category == "gradient-limits")
            gradientLimits();
        else if (category == "gradient-refusals")
            gradientRefusals();
        else if (category == "gradient-physical")
            gradientPhysical(false);
        else if (category == "gradient-chain")
            gradientPhysical(true);
        else if (category == "integration")
            integration();
        else if (category == "owners")
            integration(true);
        else
            return 2;
        std::printf("smoothing %s passed\n", argv[1]);
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "%s\n", e.what());
        return 1;
    }
}
