// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/movement/movement_builder.h>
#include <rgn/movement/movement_catalogue.h>
#include <rgn/movement/trajectory_bounds.h>
#include <rgn/support/interval_arithmetic.h>
#include "support/tracking_resource.h"
#include "support/box_world.h"
#include "simulation/movement_descriptions.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <limits>
#include <numbers>
#include <random>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace {
using namespace rgn;
void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
namespace demo = rgn::studio::simulation::demonstration;
constexpr SourceRevision profile{13, 2};
MovementDescription translation() {
    return demo::dashing({10, 20, 20, 10}, {1, 2, 3});
}
MovementDescription jumping() {
    return demo::jumping({10, 20, 20, 10}, {2, 3, 4}, 12, 12);
}
MovementCreation build(MovementDescription d, SourceRevision r) {
    return MovementBuilder(d).build(r);
}
MovementCreation buildSupported(MovementDescription d, SourceRevision r) {
    d.contact = MovementContact::continuousSupport;
    d.endpoints = EndpointSupport::required;
    return build(d, r);
}
MovementDescription airborne(MovementDescription d, double control) {
    d.contact = MovementContact::endpointSupport;
    d.endpoints = EndpointSupport::forbidden;
    d.maximumControlAcceleration = control;
    return d;
}
MovementRequest request() {
    return {{{0, 0, 0}, {}, MovementSupport{1}, 0}, {{4, 0, 0}, {}, MovementSupport{1}, 0}, {1}, 2};
}
std::shared_ptr<const MovementModel> walk() {
    return buildSupported(translation(), profile).model;
}
std::shared_ptr<const MovementModel> dash() {
    return build(translation(), profile).model;
}
std::shared_ptr<const MovementModel> jump() {
    return build(jumping(), profile).model;
}
MovementRequest flightRequest() {
    return {{{0, 4, 0}, {}, {}, 0}, {{4, 6, 3}, {}, {}, 0}, {1}, 2};
}
std::shared_ptr<const MovementModel> flight() {
    return build(airborne(translation(), 25), profile).model;
}

using rgn_tests::BoxWorld;

MovementPreparation
prepare(const MovementModel& model, BoxWorld& world, MovementRequest r = request()) {
    WorkBudget work(1000000);
    return prepareMovement(
        model, r, world, {1 << 20, 1e-8, 1e-8}, work, *std::pmr::new_delete_resource());
}
void expect(const MovementPreparation& result,
            MovementStatus status,
            MovementRefusal reason = MovementRefusal::none) {
    require(result.status == status, "movement status");
    require(result.refusal == reason, "movement refusal");
    require(bool(result.candidate) == (status == MovementStatus::ready), "candidate publication");
}
MovementSample at(const MovementModel& model, const MovementCandidate& c, double t) {
    WorkBudget work(100);
    WorkContext context{work, *std::pmr::new_delete_resource()};
    const auto result = model.sample(c, t, context);
    require(result.status == MovementStatus::ready, "sample ready");
    return result.sample;
}
void close(Vec3 a, Vec3 b, double tolerance = 1e-8) {
    require((a - b).length() <= tolerance, "sample agreement");
}

class PoseWorld final : public MovementWorld {
public:
    explicit PoseWorld(std::uint64_t pose, SourceRevision source = {7, 1})
        : source_(source), pose_(pose) {}

    SourceRevision revision() const noexcept override {
        return source_;
    }
    Vec3 gravity() const noexcept override {
        if (reviseDuringGravity)
            ++source_.revision;
        return {0, -10, 0};
    }
    MovementPoseSample samplePose(SourceRevision model,
                                  const MovementRequest& request,
                                  double elapsed,
                                  WorkContext& context) override {
        require(model == profile && request.body.value == 1, "world pose receives model and body");
        ++samples;
        if (!context.work.consume(1))
            return {MovementStatus::workLimit, {}};
        if (reviseDuringSample)
            ++source_.revision;
        if (elapsed == 0)
            return {MovementStatus::ready, request.initial.hostState};
        if (elapsed == request.duration)
            return {MovementStatus::ready, wrongEndpoint ? 0 : request.terminal.hostState};
        return {interiorStatus, pose_};
    }
    MovementBodyCheck
    validate(const MovementCandidate&, MovementTrajectory& trajectory, WorkContext&) override {
        ++validations;
        const auto sampled = trajectory.sample(trajectory.duration() * .5);
        if (sampled.status == MovementStatus::ready && sampled.sample.hostState != pose_)
            return {MovementStatus::refused, MovementRefusal::capability, {}, source_};
        return {
            MovementStatus::ready, MovementRefusal::none, MovementCoverage::wholeMovement, source_};
    }

    unsigned samples{}, validations{};
    bool wrongEndpoint{}, reviseDuringSample{}, reviseDuringGravity{};
    MovementStatus interiorStatus{MovementStatus::ready};

private:
    mutable SourceRevision source_;
    std::uint64_t pose_;
};

void worldPose() {
    auto& memory = *std::pmr::new_delete_resource();
    WorkBudget setup(1024);
    const auto definition = MovementBuilder(translation()).poseFromWorld(true).description();
    require(definition && definition->poseFromWorld, "explicit pose service declaration");
    const double duration = request().duration;
    const std::array entries{
        MovementCatalogueInput{"pose", profile, *definition, {10, {&duration, 1}}}};
    auto catalogue =
        MovementCatalogueBuilder().entries(entries).build({70, 1}, {1, 32, 1, 8192}, setup, memory);
    require(bool(catalogue.catalogue), "shared pose catalogue");
    const auto model = catalogue.catalogue->find("pose")->choice().model;
    catalogue.catalogue.reset();
    auto input = request();
    input.initial.hostState = 11;
    input.terminal.hostState = 12;
    const auto prepare = [&](MovementWorld& world, WorkBudget& work) {
        return prepareMovement(*model, input, world, {1 << 18, 1e-8, 1e-8}, work, memory);
    };
    const auto sample =
        [&](const MovementCandidate& candidate, MovementWorld& world, WorkBudget& work) {
            return sampleMovement(*model, candidate, 1, world, 1 << 18, work, memory);
        };

    PoseWorld first(51), second(52, {8, 1});
    WorkBudget firstWork(1024), secondWork(1024);
    const auto a = prepare(first, firstWork), b = prepare(second, secondWork);
    expect(a, MovementStatus::ready);
    expect(b, MovementStatus::ready);
    const auto x = sample(*a.candidate, first, firstWork),
               y = sample(*b.candidate, second, secondWork);
    require(x.status == MovementStatus::ready && y.status == MovementStatus::ready
                && x.sample.hostState == 51 && y.sample.hostState == 52 && first.samples == 4
                && second.samples == 4,
            "one immutable model samples the respective world");
    close(x.sample.position, y.sample.position);
    require(sample(*a.candidate, second, secondWork).status == MovementStatus::stale
                && second.samples == 4,
            "a candidate cannot use another world's pose service");
    WorkContext context{firstWork, memory};
    require(model->sample(*a.candidate, 1, context).status == MovementStatus::unsupported,
            "direct sampling cannot substitute a constant pose");

    BoxWorld missing;
    WorkBudget missingWork(1024);
    expect(prepare(missing, missingWork), MovementStatus::unsupported);
    PoseWorld badEndpoint(51);
    badEndpoint.wrongEndpoint = true;
    WorkBudget endpointWork(1024);
    expect(prepare(badEndpoint, endpointWork), MovementStatus::refused, MovementRefusal::endpoint);
    require(badEndpoint.validations == 0, "endpoint mismatch precedes body validation");

    PoseWorld ignored(51);
    ignored.interiorStatus = MovementStatus::callbackFailure;
    WorkBudget ignoredWork(1024);
    expect(prepare(ignored, ignoredWork), MovementStatus::callbackFailure);
    require(ignored.validations == 1, "failed nested pose sample is sticky");

    WorkBudget shortWork(3);
    require(sample(*a.candidate, first, shortWork).status == MovementStatus::workLimit
                && shortWork.used() <= shortWork.limit(),
            "pose sampling consumes the same grant");
    first.reviseDuringSample = true;
    WorkBudget staleWork(1024);
    require(sample(*a.candidate, first, staleWork).status == MovementStatus::stale,
            "sample rejects an epoch changed during callback");

    input.initial.hostState = 0;
    input.terminal.hostState = 0;
    WorkBudget unchangedWork(1024);
    expect(prepare(missing, unchangedWork), MovementStatus::ready);
}

// A host model with a non-polynomial time law and coarser (but whole-interval)
// bounds. No consumer dispatch or built-in enum branch is needed for this model.
struct CosineModel final : MovementModel {
    SourceRevision revision() const noexcept override {
        return {55, 1};
    }
    MovementPrediction
    predict(const MovementRequest& r, Vec3, WorkContext& context) const override {
        if (!context.work.consume(1))
            return {MovementStatus::workLimit, MovementRefusal::none, {}};
        if (r.initial.velocity != Vec3{} || r.terminal.velocity != Vec3{}
            || r.initial.hostState != r.terminal.hostState)
            return {MovementStatus::unsupported, MovementRefusal::capability, {}};
        return {MovementStatus::ready,
                MovementRefusal::none,
                {{}, {}, 9, 8, MovementContact::endpointSupport, 71}};
    }
    MovementSampleResult
    sample(const MovementCandidate& c, double t, WorkContext& context) const override {
        require(c.program().extension == 71, "host program token");
        if (!context.work.consume(1))
            return {MovementStatus::workLimit, {}};
        const auto& r = c.request();
        const auto u = t / r.duration, pi = std::numbers::pi;
        const auto delta = r.terminal.position - r.initial.position;
        const auto position =
            t == 0 ? r.initial.position
            : t == r.duration
                ? r.terminal.position
                : r.initial.position + delta * std::clamp((1 - std::cos(pi * u)) / 2, 0., 1.);
        const auto velocity =
            t == 0 || t == r.duration ? Vec3{} : delta * (pi * std::sin(pi * u) / (2 * r.duration));
        return {MovementStatus::ready,
                {position,
                 velocity,
                 delta * (pi * pi * std::cos(pi * u) / (2 * r.duration * r.duration)),
                 r.initial.hostState}};
    }
    MovementBoundsResult
    bounds(const MovementCandidate& c, double, double, WorkContext& context) const override {
        if (!context.work.consume(1))
            return {MovementStatus::workLimit, {}};
        const auto a = c.request().initial.position, b = c.request().terminal.position;
        return {MovementStatus::ready,
                Aabb::fromCorners({std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z)},
                                  {std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z)})};
    }
};

struct InstrumentedModel final : MovementModel {
    std::shared_ptr<const MovementModel> base{dash()};
    mutable SourceRevision version{88, 1};
    std::function<void(WorkContext&)> onPredict, onSample, onBounds;
    bool badEndpoint{}, missingBounds{}, badNumber{};
    SourceRevision revision() const noexcept override {
        return version;
    }
    MovementPrediction
    predict(const MovementRequest& r, Vec3 g, WorkContext& context) const override {
        if (onPredict)
            onPredict(context);
        return base->predict(r, g, context);
    }
    MovementSampleResult
    sample(const MovementCandidate& c, double t, WorkContext& context) const override {
        if (onSample)
            onSample(context);
        auto result = base->sample(c, t, context);
        if (badEndpoint)
            result.sample.position.x += 1;
        if (badNumber)
            result.sample.acceleration.x = std::numeric_limits<double>::quiet_NaN();
        return result;
    }
    MovementBoundsResult
    bounds(const MovementCandidate& c, double a, double b, WorkContext& context) const override {
        if (onBounds)
            onBounds(context);
        auto result = base->bounds(c, a, b, context);
        if (missingBounds)
            result.bounds.reset();
        return result;
    }
};

void extensions() {
    BoxWorld world;
    // Every section is explicit. Selecting nullopt is a deliberate policy;
    // omitting velocity/control selection must not silently choose one.
    for (unsigned missing = 0; missing < 5; ++missing) {
        MovementBuilder builder;
        if (missing != 0)
            builder.kinematics({10, 20, 20, 10}, MovementMetric::spatial);
        if (missing != 1)
            builder.objective({1, 2, 3});
        if (missing != 2)
            builder.contacts(MovementContact::endpointSupport, EndpointSupport::any);
        if (missing != 3)
            builder.velocityTransfer(std::nullopt);
        if (missing != 4)
            builder.controlAcceleration(std::nullopt);
        require(!builder.description()
                    && builder.build(profile).status == MovementStatus::invalidSettings,
                "missing declaration section refuses");
    }
    auto builder = MovementBuilder()
                       .kinematics({10, 20, 20, 10}, MovementMetric::spatial)
                       .objective({1, 2, 3})
                       .contacts(MovementContact::endpointSupport, EndpointSupport::any)
                       .velocityTransfer(std::nullopt)
                       .controlAcceleration(std::nullopt);
    const auto declared = builder.build(profile);
    builder.objective({7, 9, -2});
    const auto old = prepare(*declared.model, world),
               updated = prepare(*builder.build({13, 6}).model, world);
    expect(old, MovementStatus::ready);
    expect(updated, MovementStatus::ready);
    require(old.candidate->program().cost == 4 && updated.candidate->program().cost == 23,
            "built model freezes declaration, subsequent builder edits independent");
    auto flying = prepare(*flight(), world, flightRequest());
    expect(flying, MovementStatus::ready);
    require(flying.candidate->program().initialVelocityChange == Vec3{}
                && flying.candidate->program().terminalVelocityChange == Vec3{},
            "flight has no launch/landing impulse");
    auto flightConfig = translation();
    flightConfig.objective.costPerSecond = 3;
    flightConfig.objective.fixedCost = 5;
    flightConfig.objective.priority = -2;
    auto configuredFlight = build(airborne(flightConfig, 25), {13, 5});
    auto configured = prepare(*configuredFlight.model, world, flightRequest());
    expect(configured, MovementStatus::ready);
    require(configured.candidate->program().cost == 11
                && configured.candidate->program().priority == -2
                && configured.candidate->modelRevision() == SourceRevision{13, 5},
            "flight owns explicit profile objective and provenance");
    for (double invalid :
         {-1., std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN()})
        require(build(airborne(translation(), invalid), profile).status
                    == MovementStatus::invalidSettings,
                "invalid public thrust limit");
    flightConfig.limits.maximumSpeed = -1;
    require(build(airborne(flightConfig, 25), profile).status == MovementStatus::invalidSettings,
            "flight validates shared motion settings");
    const auto retained = std::make_shared<CosineModel>();
    auto host = prepare(*retained, world);
    expect(host, MovementStatus::ready);
    require(host.candidate->program().extension == 71 && host.candidate->program().priority == 8,
            "custom metadata");
    close(at(*retained, *host.candidate, 1).position, {2, 0, 0});
    const auto native = walk();
    auto settings = translation();
    settings.objective.costPerSecond = 5;
    settings.objective.priority = -7;
    auto expensive = buildSupported(settings, {13, 3}).model;
    auto a = prepare(*native, world), b = prepare(*expensive, world);
    expect(a, MovementStatus::ready);
    expect(b, MovementStatus::ready);
    require(a.candidate->program().cost == 4 && b.candidate->program().cost == 12,
            "per-profile costs");
    require(b.candidate->program().priority == -7
                && b.candidate->modelRevision() == SourceRevision{13, 3},
            "profile provenance");
    settings.limits.maximumRange = 1;
    expect(prepare(*buildSupported(settings, {13, 4}).model, world),
           MovementStatus::refused,
           MovementRefusal::range);
    settings = translation();
    settings.limits.maximumSpeed = -1;
    require(buildSupported(settings, profile).status == MovementStatus::invalidSettings,
            "negative setting");
    settings = translation();
    settings.objective.costPerSecond = std::numeric_limits<double>::infinity();
    require(build(settings, profile).status == MovementStatus::invalidSettings, "infinite setting");
    auto js = jumping();
    js.limits.maximumDuration = 0;
    require(build(js, profile).status == MovementStatus::invalidSettings, "zero duration setting");
    js = jumping();
    js.velocityTransfer->departureVelocity.maximum = std::numeric_limits<double>::quiet_NaN();
    require(build(js, profile).status == MovementStatus::invalidSettings, "NaN setting");
}

void physical() {
    BoxWorld world;
    auto composed = translation();
    composed.contact = MovementContact::continuousSupport;
    composed.endpoints = EndpointSupport::required;
    composed.maximumControlAcceleration = 25;
    expect(prepare(*build(composed, profile).model, world), MovementStatus::ready);
    auto transfer = jumping();
    transfer.contact = MovementContact::endpointSupport;
    transfer.endpoints = EndpointSupport::forbidden;
    const auto infinity = std::numeric_limits<double>::infinity();
    transfer.velocityTransfer->initialChange = {-infinity, infinity};
    transfer.velocityTransfer->terminalChange = {-infinity, infinity};
    auto free = request();
    free.initial.support.reset();
    free.terminal.support.reset();
    free.initial.velocity.y = 20;
    free.terminal.velocity.y = -20;
    const auto changed = prepare(*build(transfer, profile).model, world, free);
    expect(changed, MovementStatus::ready);
    close(changed.candidate->program().initialVelocityChange, {0, -10, 0});
    close(changed.candidate->program().terminalVelocityChange, {0, -10, 0});
    world.kicks = false;
    auto flying = flightRequest();
    auto model = flight();
    expect(prepare(*model, world, flying), MovementStatus::ready);
    const auto middle = (flying.initial.position + flying.terminal.position) * .5;
    world.obstacles = {*Aabb::fromCorners(middle - Vec3{.1, .1, .1}, middle + Vec3{.1, .1, .1})};
    expect(prepare(*model, world, flying), MovementStatus::refused, MovementRefusal::collision);
    world.obstacles.clear();
    auto hover = flying;
    hover.terminal = hover.initial;
    expect(prepare(*build(airborne(translation(), 9), profile).model, world, hover),
           MovementStatus::refused,
           MovementRefusal::acceleration);
    expect(prepare(*build(airborne(translation(), 11), profile).model, world, hover),
           MovementStatus::ready);
    auto falling = hover;
    falling.initial.position = {0, 30, 0};
    falling.terminal.position = {0, 10, 0};
    falling.terminal.velocity = {0, -20, 0};
    auto fallingSettings = translation();
    fallingSettings.limits.maximumSpeed = 100;
    fallingSettings.limits.maximumAcceleration = 100;
    fallingSettings.limits.maximumRange = 100;
    expect(prepare(*build(airborne(fallingSettings, 1e-10), profile).model, world, falling),
           MovementStatus::ready);
    // Natural gravity supplies the acceleration; this tiny explicit allowance
    // covers rounded derivative controls, not a hidden thrust or retry.
    world.field = {};
    expect(prepare(*build(airborne(translation(), 0), profile).model, world, hover),
           MovementStatus::ready);
    world.field = {0, -10, 0};
    world.kicks = true;
    for (const auto& model : {walk(), dash(), jump()})
        expect(prepare(*model, world), MovementStatus::ready);
    auto r = request();
    r.initial.support.reset();
    expect(prepare(*walk(), world, r), MovementStatus::refused, MovementRefusal::support);
    expect(prepare(*jump(), world, r), MovementStatus::refused, MovementRefusal::support);
    r.terminal.support.reset();
    expect(prepare(*dash(), world, r), MovementStatus::ready);
    r = request();
    r.terminal.position = {25, 0, 0};
    expect(prepare(*jump(), world, r), MovementStatus::refused, MovementRefusal::range);
    r = request();
    r.duration = 3;
    expect(prepare(*jump(), world, r), MovementStatus::refused, MovementRefusal::launch);
    // Existing upward velocity must not disguise an excessive takeoff speed.
    r.initial.velocity = {0, 5, 0};
    expect(prepare(*jump(), world, r), MovementStatus::refused, MovementRefusal::launch);
    r = request();
    r.duration = 2.5;
    r.initial.position.y = 1;
    r.terminal.velocity.y = -5;
    expect(prepare(*jump(), world, r), MovementStatus::refused, MovementRefusal::launch);
    auto landing = jumping();
    landing.velocityTransfer->departureVelocity.maximum = 20;
    landing.velocityTransfer->arrivalVelocity.maximum = 12;
    expect(prepare(*build(landing, profile).model, world, r),
           MovementStatus::refused,
           MovementRefusal::landing);
    r = request();
    r.terminal.position.y = 2;
    expect(prepare(*walk(), world, r), MovementStatus::refused, MovementRefusal::support);
    world.kicks = false;
    expect(prepare(*jump(), world), MovementStatus::unsupported, MovementRefusal::capability);
    world.kicks = true;
    world.obstacles.push_back(*Aabb::fromCorners({1.9, -1, -1}, {2.1, 1, 1}));
    expect(prepare(*dash(), world), MovementStatus::refused, MovementRefusal::collision);
    expect(prepare(*walk(), world), MovementStatus::refused, MovementRefusal::collision);
    // Jump passes above the obstacle that intercepts a dash with identical ends.
    expect(prepare(*jump(), world), MovementStatus::ready);
    world.obstacles = {*Aabb::fromCorners({1.9, 4.8, -1}, {2.1, 5.2, 1})};
    expect(prepare(*jump(), world), MovementStatus::refused, MovementRefusal::collision);
    // Reference curve is clear; the widened body's flank is not.
    world.obstacles = {*Aabb::fromCorners({1.9, -1, .4}, {2.1, 1, .6})};
    expect(prepare(*dash(), world), MovementStatus::ready);
    world.shape = studio::simulation::BodyBoxes({.2, .5, .5});
    expect(prepare(*dash(), world), MovementStatus::refused, MovementRefusal::collision);
    world.obstacles.clear();
    r = request();
    r.initial.support = MovementSupport{99};
    expect(prepare(*walk(), world, r), MovementStatus::refused, MovementRefusal::support);
    // Same obstruction across scale, translation, axis and route direction;
    // nothing in the production models depends on fixture identity/coordinates.
    for (double scale : {.5, 1., 3.})
        for (bool reverse : {false, true})
            for (bool rotate : {false, true}) {
                BoxWorld changed;
                changed.field = {0, -10 * scale, 0};
                changed.shape =
                    studio::simulation::BodyBoxes(changed.shape.envelope().maximum() * scale);
                auto mapped = [&](Vec3 p) {
                    return (rotate ? Vec3{p.z, p.y, p.x} : p) * scale + Vec3{1000, 0, -1000};
                };
                auto varied = request();
                varied.initial.position = mapped({0, 0, 0});
                varied.terminal.position = mapped({4, 0, 0});
                if (reverse)
                    std::swap(varied.initial, varied.terminal);
                const auto centre = mapped({2, 0, 0});
                changed.obstacles.push_back(*Aabb::fromCorners(centre - Vec3{.1, 1, .1} * scale,
                                                               centre + Vec3{.1, 1, .1} * scale));
                auto ts = translation();
                ts.limits.maximumSpeed *= scale;
                ts.limits.maximumAcceleration *= scale;
                ts.limits.maximumRange *= scale;
                auto js = jumping();
                js.limits.maximumSpeed *= scale;
                js.limits.maximumAcceleration *= scale;
                js.limits.maximumRange *= scale;
                js.velocityTransfer->departureVelocity.maximum *= scale;
                js.velocityTransfer->arrivalVelocity.maximum *= scale;
                js.velocityTransfer->arrivalVelocity.minimum *= scale;
                expect(prepare(*build(ts, profile).model, changed, varied),
                       MovementStatus::refused,
                       MovementRefusal::collision);
                expect(prepare(*build(js, profile).model, changed, varied), MovementStatus::ready);
            }
}

void intervalProducts() {
    using interval_detail::Interval;
    const auto oracle = [](Interval a, Interval b) -> Interval {
        const auto nan = std::numeric_limits<double>::quiet_NaN();
        if (!a.valid() || !b.valid())
            return {nan, nan};
        if ((a.lo == 0 && a.hi == 0) || (b.lo == 0 && b.hi == 0))
            return {0, 0};
        const std::array corners{a.lo * b.lo, a.lo * b.hi, a.hi * b.lo, a.hi * b.hi};
        const auto [low, high] = std::ranges::minmax(corners);
        if (!std::isfinite(low) || !std::isfinite(high))
            return {nan, nan};
        const auto infinity = std::numeric_limits<double>::infinity();
        return {std::nextafter(low, -infinity), std::nextafter(high, infinity)};
    };
    const auto same = [](double expected, double actual) {
        return std::bit_cast<std::uint64_t>(expected) == std::bit_cast<std::uint64_t>(actual)
               || (std::isnan(expected) && std::isnan(actual));
    };
    const auto check = [&](Interval a, Interval b) {
        const auto expected = oracle(a, b);
        const auto result = interval_detail::mul(a, b);
        require(same(expected.lo, result.lo) && same(expected.hi, result.hi),
                "interval product matches the exhaustive corner enclosure");
    };
    constexpr auto infinity = std::numeric_limits<double>::infinity();
    constexpr auto largest = std::numeric_limits<double>::max();
    constexpr auto normal = std::numeric_limits<double>::min();
    constexpr auto subnormal = std::numeric_limits<double>::denorm_min();
    constexpr std::array edges{-infinity,
                               -largest,
                               -16.,
                               -normal,
                               -subnormal,
                               -0.,
                               0.,
                               subnormal,
                               normal,
                               .5,
                               1.,
                               16.,
                               largest,
                               infinity,
                               std::numeric_limits<double>::quiet_NaN()};
    for (double a : edges)
        for (double b : edges)
            for (double c : edges)
                for (double d : edges)
                    check({a, b}, {c, d});

    std::mt19937_64 random{0x72676e};
    const auto sample = [&] {
        double lo = std::bit_cast<double>(static_cast<std::uint64_t>(random()));
        double hi = std::bit_cast<double>(static_cast<std::uint64_t>(random()));
        if (lo > hi)
            std::swap(lo, hi);
        return Interval{lo, hi};
    };
    for (unsigned trial = 0; trial < 100'000; ++trial) {
        const auto first = sample();
        check(first, sample());
    }
}

void numerics() {
    intervalProducts();
    BoxWorld world;
    auto flying = flightRequest();
    const auto flyer = flight();
    // Independent analytic Hermite curve with zero endpoint velocities. The
    // same curve in rotated uniform gravity needs different control effort,
    // not a different geometric position or an implicit ballistic jump.
    for (const Vec3 gravity : {Vec3{0, -10, 0}, Vec3{0, 0, -10}, Vec3{}}) {
        world.field = gravity;
        const auto proposed = prepare(*flyer, world, flying);
        expect(proposed, MovementStatus::ready);
        const auto delta = flying.terminal.position - flying.initial.position;
        for (unsigned i = 0; i <= 64; ++i) {
            const auto u = i / 64., t = u * flying.duration;
            const auto sample = at(*flyer, *proposed.candidate, t);
            close(sample.position, flying.initial.position + delta * (u * u * (3 - 2 * u)));
            close(sample.velocity, delta * (6 * u * (1 - u) / flying.duration));
            close(sample.acceleration,
                  delta * ((6 - 12 * u) / (flying.duration * flying.duration)));
            require((sample.acceleration - gravity).length() <= 25,
                    "whole flight control effort respects profile bound");
        }
    }
    world.field = {0, -10, 0};
    auto model = jump();
    auto ready = prepare(*model, world);
    expect(ready, MovementStatus::ready);
    close(ready.candidate->program().initialVelocityChange, {0, 10, 0});
    close(ready.candidate->program().terminalVelocityChange, {0, 10, 0});
    for (unsigned i = 0; i <= 100; ++i) {
        const auto t = 2. * i / 100, u = t / 2;
        const auto s = at(*model, *ready.candidate, t);
        close(s.position, {4 * u * u * (3 - 2 * u), 10 * t - 5 * t * t, 0});
        close(s.velocity, {12 * u * (1 - u), 10 - 10 * t, 0});
        close(s.acceleration, {6 - 12 * u, -10, 0});
    }
    std::mt19937_64 random(0x9f3a);
    std::uniform_real_distribution<double> coordinate(-100, 100), duration(.5, 4), unit(0, 1);
    auto settings = translation();
    settings.limits.maximumSpeed = 100000;
    settings.limits.maximumAcceleration = 100000;
    settings.limits.maximumRange = 10000;
    auto curve = build(settings, profile).model;
    for (unsigned trial = 0; trial < 160; ++trial) {
        auto r = request();
        r.duration = duration(random);
        r.initial.position = {coordinate(random), coordinate(random), coordinate(random)};
        r.terminal.position = {coordinate(random), coordinate(random), coordinate(random)};
        r.initial.velocity = {coordinate(random), coordinate(random), coordinate(random)};
        r.terminal.velocity = {coordinate(random), coordinate(random), coordinate(random)};
        if (trial % 3 == 0) {
            r.initial.position = r.initial.position + Vec3{1e8, -1e8, 1e8};
            r.terminal.position = r.terminal.position + Vec3{1e8, -1e8, 1e8};
        }
        WorkBudget work(100000);
        WorkContext context{work, *std::pmr::new_delete_resource()};
        auto candidate = prepareMovement(*curve, r, world, {0, 1e-6, 1e-6}, work, context.memory);
        expect(candidate, MovementStatus::ready);
        close(at(*curve, *candidate.candidate, 0).velocity, r.initial.velocity, 1e-6);
        close(at(*curve, *candidate.candidate, r.duration).velocity, r.terminal.velocity, 1e-6);
        auto a = unit(random) * r.duration, b = unit(random) * r.duration;
        if (a > b)
            std::swap(a, b);
        // The smallest positive time divided by a duration >=1 rounds to
        // zero or one subnormal step. The outward lower endpoint is thus
        // zero in both queries. Keep this partial interval as an independent
        // comparison through the general de Casteljau implementation.
        const auto before = work.used();
        const auto whole = curve->bounds(*candidate.candidate, 0, r.duration, context);
        require(whole.status == MovementStatus::ready && whole.bounds && work.used() == before + 1,
                "whole cubic bound uses one model credit");
        if (r.duration >= 1) {
            const auto reference = curve->bounds(*candidate.candidate,
                                                 std::numeric_limits<double>::denorm_min(),
                                                 r.duration,
                                                 context);
            require(reference.status == whole.status && reference.bounds
                        && reference.bounds->minimum() == whole.bounds->minimum()
                        && reference.bounds->maximum() == whole.bounds->maximum(),
                    "whole interval equals the rounded general enclosure");
        }
        const auto bound = curve->bounds(*candidate.candidate, a, b, context);
        require(bound.status == MovementStatus::ready && bool(bound.bounds), "subinterval bound");
        for (unsigned j = 0; j <= 100; ++j) {
            const auto t = j == 100 ? b : a + (b - a) * j / 100;
            const auto sample = curve->sample(*candidate.candidate, t, context);
            require(sample.status == MovementStatus::ready
                        && bound.bounds->classify(sample.sample.position) == PointRelation::inside
                        && whole.bounds->classify(sample.sample.position) == PointRelation::inside,
                    "interval encloses samples");
        }
        const auto atEnd = curve->bounds(*candidate.candidate, r.duration, r.duration, context);
        require(atEnd.bounds
                    && atEnd.bounds->classify(r.terminal.position) == PointRelation::inside,
                "zero interval encloses endpoint");
    }
    // Translation must not inflate a subinterval into the entire control hull.
    // That destroys collision refinement at otherwise identical distant sites.
    auto native = dash();
    auto base = prepare(*native, world);
    expect(base, MovementStatus::ready);
    WorkBudget boundsWork(100000);
    WorkContext boundsContext{boundsWork, *std::pmr::new_delete_resource()};
    auto reference = native->bounds(*base.candidate, .8, 1, boundsContext);
    const auto width = reference.bounds->maximum().x - reference.bounds->minimum().x;
    for (double origin : {1e3, 1e8, 1e12}) {
        auto translatedRequest = request();
        translatedRequest.initial.position.x += origin;
        translatedRequest.terminal.position.x += origin;
        auto translated = prepare(*native, world, translatedRequest);
        expect(translated, MovementStatus::ready);
        auto bounded = native->bounds(*translated.candidate, .8, 1, boundsContext);
        const auto ulp = std::nextafter(origin, std::numeric_limits<double>::infinity()) - origin;
        require(bounded.bounds->maximum().x - bounded.bounds->minimum().x <= width + 32 * ulp,
                "translation inflated interval bound");
        for (unsigned i = 0; i <= 100; ++i) {
            const auto time = .8 + .2 * i / 100;
            require(bounded.bounds->classify(at(*native, *translated.candidate, time).position)
                        == PointRelation::inside,
                    "translated interval coverage");
        }
    }
    // Rotation of the gravity axis uses the same ballistic calculation.
    world.field = {0, 0, -10};
    auto r = request();
    r.terminal.position = {0, 4, 0};
    auto rotated = prepare(*model, world, r);
    expect(rotated, MovementStatus::ready);
    close(at(*model, *rotated.candidate, 1).position, {0, 2, 5});
    world.field = {};
    expect(prepare(*model, world), MovementStatus::unsupported, MovementRefusal::capability);
    r = request();
    r.initial.position.x = -1e308;
    r.terminal.position.x = 1e308;
    expect(prepare(*dash(), world, r), MovementStatus::numericRange);
    r = request();
    r.duration = std::numeric_limits<double>::denorm_min();
    expect(prepare(*dash(), world, r), MovementStatus::numericRange);
    // Exact constant components survive very large translations and tiny units.
    for (double value : {1e300, std::numeric_limits<double>::denorm_min()}) {
        r = request();
        r.initial.position = r.terminal.position = {value, value, value};
        auto stationary = prepare(*dash(), world, r);
        expect(stationary, MovementStatus::ready);
        close(at(*dash(), *stationary.candidate, 1).position, r.initial.position, 0);
    }
    r = request();
    r.duration = 0;
    expect(prepare(*dash(), world, r), MovementStatus::invalidInput);
    r = request();
    r.initial.position.x = std::numeric_limits<double>::quiet_NaN();
    expect(prepare(*dash(), world, r), MovementStatus::invalidInput);
}

void validity() {
    BoxWorld world;
    InstrumentedModel model;
    auto invalid = translation();
    invalid.metric = static_cast<MovementMetric>(999);
    require(build(invalid, profile).status == MovementStatus::invalidSettings,
            "invalid metric enum");
    invalid = translation();
    invalid.endpoints = static_cast<EndpointSupport>(999);
    require(build(invalid, profile).status == MovementStatus::invalidSettings,
            "invalid endpoint enum");
    invalid = translation();
    invalid.contact = MovementContact::continuousSupport;
    invalid.endpoints = EndpointSupport::forbidden;
    require(build(invalid, profile).status == MovementStatus::invalidSettings,
            "contradictory support requirements");
    invalid = jumping();
    invalid.velocityTransfer->initialChange = {1, -1};
    require(build(invalid, profile).status == MovementStatus::invalidSettings,
            "reversed impulse interval");
    invalid = jumping();
    invalid.velocityTransfer->initialChange = {std::numeric_limits<double>::infinity(),
                                               std::numeric_limits<double>::infinity()};
    require(build(invalid, profile).status == MovementStatus::invalidSettings,
            "interval contains no finite impulse");
    auto flying = flightRequest();
    auto flyer = flight();
    for (bool initial : {false, true}) {
        auto supported = flying;
        (initial ? supported.initial : supported.terminal).support = MovementSupport{1};
        expect(
            prepare(*flyer, world, supported), MovementStatus::refused, MovementRefusal::support);
    }
    auto differentHost = flying;
    differentHost.terminal.hostState = 1;
    expect(prepare(*flyer, world, differentHost),
           MovementStatus::unsupported,
           MovementRefusal::capability);
    world.field.x = std::numeric_limits<double>::quiet_NaN();
    expect(prepare(*flyer, world, flying), MovementStatus::numericRange);
    world.field = {0, -10, 0};
    world.hook = [&](const auto&, auto&, auto&) -> std::optional<MovementBodyCheck> {
        return MovementBodyCheck{MovementStatus::unsupported,
                                 MovementRefusal::capability,
                                 MovementCoverage::wholeMovement,
                                 world.version};
    };
    expect(
        prepare(*flyer, world, flying), MovementStatus::unsupported, MovementRefusal::capability);
    world.hook = {};
    {
        PoseWorld changingGravity(0);
        changingGravity.reviseDuringGravity = true;
        const auto revision = changingGravity.revision();
        unsigned predictions = 0;
        model.onPredict = [&](WorkContext&) { ++predictions; };
        const auto prepareWith = [&](WorkBudget& work) {
            return prepareMovement(model,
                                   request(),
                                   changingGravity,
                                   {1 << 18, 1e-8, 1e-8},
                                   work,
                                   *std::pmr::new_delete_resource());
        };
        WorkBudget empty(0), one(1);
        expect(prepareWith(empty), MovementStatus::workLimit);
        require(changingGravity.revision() == revision && empty.used() == 0,
                "an exhausted attempt does not query gravity");
        const auto stale = prepareWith(one);
        require(predictions == 0,
                "gravity from a changed revision cannot reach the movement model");
        expect(stale, MovementStatus::stale);
        require(changingGravity.revision() != revision && changingGravity.validations == 0
                    && stale.statistics.work == one.used() && one.used() == 1,
                "a changed world stops before validation and preserves the visited work");
    }
    model.onPredict = [&](WorkContext&) { ++world.version.revision; };
    expect(prepare(model, world), MovementStatus::stale);
    model.onPredict = {};
    model.onSample = [&](WorkContext&) { ++model.version.revision; };
    expect(prepare(model, world), MovementStatus::stale);
    model.onSample = {};
    model.onBounds = [](WorkContext&) { throw std::runtime_error("host failure"); };
    expect(prepare(model, world), MovementStatus::callbackFailure);
    model.onBounds = {};
    model.badEndpoint = true;
    expect(prepare(model, world), MovementStatus::refused, MovementRefusal::endpoint);
    model.badEndpoint = false;
    model.missingBounds = true;
    expect(prepare(model, world), MovementStatus::invalidInput);
    model.missingBounds = false;
    model.badNumber = true;
    expect(prepare(model, world), MovementStatus::numericRange);
    model.badNumber = false;
    world.hook = [&](const auto&, auto&, auto&) -> std::optional<MovementBodyCheck> {
        return MovementBodyCheck{MovementStatus::ready,
                                 MovementRefusal::none,
                                 MovementCoverage::endpoints,
                                 world.version};
    };
    expect(prepare(model, world), MovementStatus::unsupported, MovementRefusal::coverage);
    world.hook = [&](const auto&, auto&, auto&) -> std::optional<MovementBodyCheck> {
        auto result = world.answer(MovementStatus::ready);
        ++result.source.revision;
        return result;
    };
    expect(prepare(model, world), MovementStatus::stale);
    world.hook = [&](const auto&, auto&, auto&) -> std::optional<MovementBodyCheck> {
        ++world.version.revision;
        return world.answer(MovementStatus::ready);
    };
    expect(prepare(model, world), MovementStatus::stale);
    world.hook = [&](const auto&, auto& trajectory, auto&) -> std::optional<MovementBodyCheck> {
        static_cast<void>(trajectory.sample(-1));
        return world.answer(MovementStatus::ready);
    };
    expect(prepare(model, world), MovementStatus::invalidInput);
    world.hook = [&](const auto&, auto& trajectory, auto&) -> std::optional<MovementBodyCheck> {
        static_cast<void>(trajectory.bounds(1, 0));
        return world.answer(MovementStatus::ready);
    };
    expect(prepare(model, world), MovementStatus::invalidInput);
    world.hook = [&](const auto&, auto& trajectory, auto&) -> std::optional<MovementBodyCheck> {
        model.onSample = [](WorkContext&) { throw std::runtime_error("ignored host failure"); };
        static_cast<void>(trajectory.sample(1));
        model.onSample = {};
        return world.answer(MovementStatus::ready);
    };
    expect(prepare(model, world), MovementStatus::callbackFailure);
    world.hook = {};
    auto r = request();
    r.terminal.hostState = 1;
    expect(prepare(*walk(), world, r), MovementStatus::unsupported, MovementRefusal::capability);
    r = request();
    r.body = {999};
    expect(prepare(*dash(), world, r), MovementStatus::unsupported, MovementRefusal::capability);
    world.hook = [](const auto&, auto&, auto&) -> std::optional<MovementBodyCheck> {
        throw std::runtime_error("world failure");
    };
    expect(prepare(model, world), MovementStatus::callbackFailure);
}

// Real callback with eight independent sub-intervals. Both modes use the same
// credits and observe the same corners. The scalar mode is the profiling control.
void measureBounds(bool grouped) {
    BoxWorld world;
    auto model = dash();
    double width = 0;
    world.hook =
        [&](const auto&, auto& trajectory, auto& context) -> std::optional<MovementBodyCheck> {
        const auto start = context.work.used();
        for (int pass = 0; pass < 256; ++pass) {
            if (grouped) {
                std::array<TrajectoryInterval, 8> rows{};
                for (std::size_t i = 0; i < rows.size(); ++i)
                    rows[i] = {i * .25, (i + 1) * .25};
                auto report = queryTrajectoryBounds(trajectory, rows);
                require(report.status == MovementStatus::ready && report.completed == rows.size(),
                        "batch enclosure");
                for (const auto& row : rows)
                    width += row.bounds->maximum().x - row.bounds->minimum().x;
                continue;
            }
            for (int i = 0; i < 8; ++i) {
                auto result = trajectory.bounds(i * .25, (i + 1) * .25);
                require(result.status == MovementStatus::ready && result.bounds,
                        "scalar enclosure");
                width += result.bounds->maximum().x - result.bounds->minimum().x;
            }
        }
        require(context.work.used() - start == 2 * 256 * 8, "one trajectory and one model credit");
        return world.answer(MovementStatus::ready);
    };
    for (int run = 0; run < 160; ++run)
        expect(prepare(*model, world), MovementStatus::ready);
    require(width > 0, "observed enclosures");
    std::printf("width=%a\n", width);
}

void boundsContract() {
    BoxWorld world;
    auto model = dash();
    for (const auto status :
         {MovementStatus::ready, MovementStatus::invalidInput, MovementStatus::workLimit}) {
        bool observed = false;
        world.hook =
            [&](const auto&, auto& trajectory, auto& context) -> std::optional<MovementBodyCheck> {
            std::array<TrajectoryInterval, 4> rows{{{1, 2}, {0, 0}, {.5, 1.5}, {0, 2}}};
            auto& work = context.work;
            auto before = work.used();
            auto empty = queryTrajectoryBounds(trajectory, {});
            require(empty.status == MovementStatus::ready && !empty.completed
                        && work.used() == before,
                    "empty batch");
            for (auto& row : rows) {
                auto scalar = trajectory.bounds(row.begin, row.end);
                require(scalar.status == MovementStatus::ready && scalar.bounds, "reference box");
                row.bounds = scalar.bounds;
            }
            auto expected = rows;
            for (auto& row : rows)
                row.bounds.reset();
            if (status == MovementStatus::invalidInput)
                rows[2].end = -1;
            if (status == MovementStatus::workLimit)
                require(work.consume(work.limit() - work.used() - 4), "two rows available");
            before = work.used();
            const auto report = queryTrajectoryBounds(trajectory, rows);
            const auto count = status == MovementStatus::ready ? rows.size() : 2;
            observed = report.status == status && report.completed == count
                       && work.used() == before + 2 * count;
            for (std::size_t i = 0; i < rows.size(); ++i) {
                const auto& box = rows[i].bounds;
                observed = observed
                           && (i < count ? box && box->minimum() == expected[i].bounds->minimum()
                                               && box->maximum() == expected[i].bounds->maximum()
                                         : !box);
            }
            return world.answer(MovementStatus::ready);
        };
        expect(prepare(*model, world), status);
        require(observed, "batch prefix, exact corners and work");
    }
}

void resources() {
    boundsContract();
    BoxWorld world;
    auto model = dash();
    rgn_tests::TrackingResource memory;
    std::printf("declaration bytes=%zu builder=%zu (model/control allocator separate)\n",
                sizeof(MovementDescription),
                sizeof(MovementBuilder));
    auto flyer = flight();
    WorkBudget flightWork(100000);
    const auto flying =
        prepareMovement(*flyer, flightRequest(), world, {0, 1e-8, 1e-8}, flightWork, memory);
    expect(flying, MovementStatus::ready);
    require(flying.statistics.peakBytes == 0 && memory.allocations == 0,
            "shared flight primitive has no per-candidate scratch allocation");
    WorkBudget shortFlight(flying.statistics.work - 1);
    expect(prepareMovement(*flyer, flightRequest(), world, {0, 1e-8, 1e-8}, shortFlight, memory),
           MovementStatus::workLimit);
    WorkBudget baseline(100000);
    auto result = prepareMovement(*model, request(), world, {0, 1e-8, 1e-8}, baseline, memory);
    expect(result, MovementStatus::ready);
    require(result.statistics.peakBytes == 0 && memory.allocations == 0,
            "native proposal allocates no scratch");
    const auto credits = result.statistics.work;
    require(credits > 0 && baseline.used() == credits, "cumulative work accounting");
    WorkBudget exact(credits);
    expect(prepareMovement(*model, request(), world, {0, 1e-8, 1e-8}, exact, memory),
           MovementStatus::ready);
    expect(prepareMovement(*model, request(), world, {0, 1e-8, 1e-8}, exact, memory),
           MovementStatus::workLimit);
    WorkBudget insufficient(credits - 1);
    expect(prepareMovement(*model, request(), world, {0, 1e-8, 1e-8}, insufficient, memory),
           MovementStatus::workLimit);
    WorkBudget none(0);
    expect(prepareMovement(*model, request(), world, {0, 1e-8, 1e-8}, none, memory),
           MovementStatus::workLimit);
    InstrumentedModel allocating;
    allocating.onPredict = [](WorkContext& context) {
        std::pmr::vector<int> scratch(&context.memory);
        scratch.resize(256);
    };
    WorkBudget work(100000);
    expect(prepareMovement(allocating, request(), world, {0, 1e-8, 1e-8}, work, memory),
           MovementStatus::memoryLimit);
    expect(prepareMovement(allocating, request(), world, {1 << 20, 1e-8, 1e-8}, work, memory),
           MovementStatus::ready);
    require(memory.live == 0 && memory.peak > 0, "arena reclaimed after success");
    memory.refuse = true;
    expect(prepareMovement(allocating, request(), world, {1 << 20, 1e-8, 1e-8}, work, memory),
           MovementStatus::allocationFailure);
    memory.refuse = false;
    allocating.onPredict = [](WorkContext& context) {
        try {
            std::pmr::vector<int> scratch(&context.memory);
            scratch.resize(256);
        } catch (const std::bad_alloc&) {}
    };
    expect(prepareMovement(allocating, request(), world, {0, 1e-8, 1e-8}, work, memory),
           MovementStatus::memoryLimit);
    allocating.onPredict = [](WorkContext& context) {
        static_cast<void>(context.work.consume(context.work.limit()));
    };
    expect(prepareMovement(allocating, request(), world, {0, 1e-8, 1e-8}, work, memory),
           MovementStatus::workLimit);
    WorkBudget valid(100000);
    allocating.onPredict = [](WorkContext& context) {
        std::pmr::vector<int> scratch(&context.memory);
        scratch.resize(256);
        throw std::runtime_error("after allocation");
    };
    expect(prepareMovement(allocating, request(), world, {1 << 20, 1e-8, 1e-8}, valid, memory),
           MovementStatus::callbackFailure);
    require(memory.live == 0, "arena reclaimed after exception");
    world.hook =
        [&](const auto&, auto& trajectory, auto& context) -> std::optional<MovementBodyCheck> {
        static_cast<void>(context.work.consume(context.work.limit()));
        static_cast<void>(trajectory.bounds(0, trajectory.duration()));
        return world.answer(MovementStatus::ready);
    };
    expect(prepareMovement(*model, request(), world, {0, 1e-8, 1e-8}, valid, memory),
           MovementStatus::workLimit);
    world.hook = [&](const auto&, auto&, auto& context) -> std::optional<MovementBodyCheck> {
        try {
            std::pmr::vector<int> scratch(&context.memory);
            scratch.resize(256);
        } catch (const std::bad_alloc&) {}
        return world.answer(MovementStatus::ready);
    };
    WorkBudget fresh(100000);
    expect(prepareMovement(*model, request(), world, {0, 1e-8, 1e-8}, fresh, memory),
           MovementStatus::memoryLimit);
    world.hook = {};
    expect(prepareMovement(*model, request(), world, {0, -1, 1e-8}, valid, memory),
           MovementStatus::invalidSettings);
    require(result.candidate->sourceRevision() == SourceRevision{7, 1}, "retained candidate value");
    auto copy = *result.candidate;
    close(at(*model, copy, 1).position, {2, 0, 0});
}
}
int main(int argc, char** argv) {
    try {
        require(argc == 2, "one movement category required");
        const std::string_view category = argv[1];
        if (category == "grouped")
            measureBounds(true);
        else if (category == "scalar")
            measureBounds(false);
        else if (category == "extensions")
            extensions();
        else if (category == "physical")
            physical();
        else if (category == "numerics")
            numerics();
        else if (category == "validity")
            validity();
        else if (category == "resources")
            resources();
        else if (category == "world-pose")
            worldPose();
        else
            throw std::runtime_error("unknown movement category");
        std::printf("movement %s: passed\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "movement: %s\n", error.what());
        return 1;
    }
}
