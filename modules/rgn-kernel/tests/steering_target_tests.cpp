// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/navigation.h>
#include <rgn/motion/avoidance.h>
#include <rgn/motion/flock.h>
#include <rgn/motion/formation.h>
#include <rgn/motion/passing_side.h>
#include <rgn/motion/queue.h>
#include <rgn/motion/steering_section.h>
#include <rgn/motion/steering_field.h>
#include <rgn/motion/surface_steering.h>
#include <rgn/motion/traffic_steering.h>
#include <rgn/motion/yield.h>
#include "support/tracking_resource.h"
#include <array>
#include <cmath>
#include <cstdio>
#include <limits>
#include <stdexcept>

namespace {
using namespace rgn;
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
bool near(Vec3 a, Vec3 b) {
    return (a - b).length() < 1e-12;
}
void status(const SteeringEvaluation& result, SteeringStatus expected) {
    require(result.status == expected
                && bool(result.velocity) == (expected == SteeringStatus::ready),
            "expected status with no partial preference");
}
struct Fixture {
    rgn_tests::TrackingResource memory;
    SteeringRegistry registry;
    MovementState observed{{}, {}, {}, 0};
    SteeringSettings settings{
        2, 4, .25, 2, 8, 8192, FleeSettings{5}, SteeringPredictionSettings{1}};
    SteeringEpoch epoch{{7, 1}, 2};
    SteeringTargetMotion motion{{0, 2, 0}, {7, 1}, {42, 1}, 1, 3};
    std::array<SteeringTerm, 1> terms{{{steeringAlgorithms::pursue, {10, 0, 0}, 1, &motion}}};
    SteeringEvaluation evaluate(WorkBudget& work, double interval = 1) {
        return registry.evaluate(terms, observed, interval, settings, work, memory, epoch);
    }
};
NavigationSettings common(SteeringSettings settings) {
    return {std::string(searchAlgorithms::aStar),
            {64, 64, 65536},
            {65536, 1e-7, 1e-7},
            {4, 65536, 65536},
            {1e-6, 1e-6, 1e-6, .125, 65536},
            65536,
            {},
            settings};
}
void configuration() {
    Fixture f;
    auto values = common(f.settings);
    NavigationOverrides profile, request;
    profile.steering = f.settings;
    profile.steering->flee->safeDistance = 12;
    request.steering = f.settings;
    request.steering->prediction->maximumPredictionTime = 0;
    NavigationOverridePolicy allowed{};
    allowed.steering = true;
    auto builder = NavigationConfigurationBuilder()
                       .common(values, {1, 1})
                       .profile(profile, {2, 1})
                       .requestPolicy(allowed);
    auto first = builder.resolve({3, 1}, 256);
    require(bool(first.configuration), "typed profile resolves");
    auto second = builder.request(request, {4, 1}).resolve({5, 1}, 256);
    require(second.configuration
                && second.configuration->values().steering->prediction->maximumPredictionTime == 0
                && first.configuration->values().steering->flee->safeDistance == 12
                && first.configuration->origins().steering == ConfigurationOrigin::profile
                && second.configuration->origins().steering == ConfigurationOrigin::request,
            "profile/request values and provenance isolated");
    request.steering->flee.reset();
    auto replaced = builder.request(request, {6, 1}).resolve({7, 1}, 256);
    require(replaced.configuration && !replaced.configuration->values().steering->flee,
            "whole section replacement never invents missing settings");
    require(builder.requestPolicy({}).resolve({8, 1}, 256).status
                == ConfigurationStatus::forbiddenOverride,
            "strategy settings still require request permission");
    values.steering->flee->safeDistance = -1;
    require(builder.requestPolicy(allowed).resolve({9, 1}, 256).status
                == ConfigurationStatus::invalidSettings,
            "masked invalid common optional settings still refuse");
    for (auto key : {steeringAlgorithms::flee,
                     steeringAlgorithms::matchVelocity,
                     steeringAlgorithms::pursue,
                     steeringAlgorithms::evade})
        require(f.registry.contains(key), "concrete strategy registered");
    WorkBudget work(1000);
    const auto configured = NavigationBuilder()
                                .configuration(*first.configuration)
                                .steer(f.registry, f.terms, f.observed, 1, work, f.memory, f.epoch);
    status(configured, SteeringStatus::ready);
    require(configured.configuration == first.configuration->provenance().effective
                && configured.epoch == f.epoch,
            "common builder propagates context and effective configuration");
}
void geometry() {
    Fixture f;
    WorkBudget work(1000);
    auto expected = *Vec3{10, 4, 0}.unit() * 2;
    auto result = f.evaluate(work);
    status(result, SteeringStatus::ready);
    require(near(*result.velocity, expected),
            "pursuit includes observation age exactly once and bounded anticipation");
    f.terms[0].strategy = steeringAlgorithms::seek;
    require(near(*f.evaluate(work).velocity, *Vec3{10, 2, 0}.unit() * 2),
            "seek uses current extrapolated target, no lookahead");
    f.terms[0].strategy = steeringAlgorithms::evade;
    f.settings.flee->safeDistance = 100;
    require(near(*f.evaluate(work).velocity, expected * (-1)),
            "evasion reuses bounded prediction and flee");
    f.terms[0].strategy = steeringAlgorithms::matchVelocity;
    f.motion.velocity = {3, 4, 0};
    require(near(*f.evaluate(work).velocity, {1.2, 1.6, 0}),
            "target velocity is capped by common cruise bound");
    f.observed.velocity = {};
    require(near(*f.evaluate(work, .25).velocity, {.6, .8, 0}),
            "matching also respects actual acceleration interval");
    f.terms[0] = {steeringAlgorithms::flee, {1, 0, 0}, 1};
    f.settings.flee->safeDistance = 5;
    require(near(*f.evaluate(work).velocity, {-2, 0, 0}),
            "flee points away inside explicit radius");
    for (Vec3 point : {Vec3{}, Vec3{5, 0, 0}, Vec3{6, 0, 0}}) {
        f.terms[0].target = point;
        require(*f.evaluate(work).velocity == Vec3{},
                "coincidence and safe-distance boundary never invent direction");
    }
    f.settings.flee->safeDistance = 0;
    f.terms[0].target = {1, 0, 0};
    require(*f.evaluate(work).velocity == Vec3{}, "zero safe distance remains literal");
    f.settings.prediction->maximumPredictionTime = 0;
    f.terms[0] = {steeringAlgorithms::pursue, {10, 0, 0}, 1, &f.motion};
    require(near(*f.evaluate(work).velocity, *Vec3{13, 4, 0}.unit() * 2),
            "zero horizon retains age compensation");
    f.settings.maximumSpeed = std::numeric_limits<double>::denorm_min();
    f.settings.prediction->maximumPredictionTime = 1;
    f.terms[0].target = {1e300, 0, 0};
    status(f.evaluate(work), SteeringStatus::ready);
    f.settings.maximumSpeed = 0;
    require(*f.evaluate(work).velocity == Vec3{}, "zero speed requires no prediction division");
}
void offsetFrame() {
    Fixture f;
    SteeringFrameObservation frame{{10, 20, 30}, {0, 2, 0}, {0, 1, 3}, {}, {}, f.epoch, {42, 2}};
    WorkBudget work(3);
    const Vec3 local{2, 3, 4};
    const auto fixed = resolveSteeringOffset(frame, local, f.epoch, work);
    require(fixed.status == SteeringStatus::ready && fixed.target && fixed.target->motion
                && near(fixed.target->position, {7, 22, 34})
                && fixed.target->motion->velocity == Vec3{},
            "fixed pose transforms forward, left and up offset components");
    frame.linearVelocity = {1, 2, 3};
    const auto translated = resolveSteeringOffset(frame, local, f.epoch, work);
    require(translated.target && translated.target->motion
                && translated.target->position == fixed.target->position
                && translated.target->motion->velocity == frame.linearVelocity,
            "translation changes only the point's instantaneous velocity");
    frame.angularVelocity = {0, 0, 2};
    const auto rotated = resolveSteeringOffset(frame, local, f.epoch, work);
    require(rotated.target && rotated.target->motion
                && rotated.target->position == fixed.target->position
                && near(rotated.target->motion->velocity, {-3, -4, 3})
                && rotated.target->motion->frame == f.epoch.frame
                && rotated.target->motion->observation == frame.revision
                && rotated.target->motion->sampledAt == f.epoch.time
                && rotated.target->motion->validUntil == f.epoch.time
                && rotated.target->motion->timeModel == SteeringTargetTimeModel::instantaneous,
            "rotating frame contributes omega cross arm and preserves the sample identity");
    require(work.used() == 3
                && resolveSteeringOffset(frame, local, f.epoch, work).status
                       == SteeringStatus::workLimit,
            "each fixed-size transformation consumes one credit");
}

void offsetValidity() {
    Fixture f;
    SteeringFrameObservation frame{{}, {1, 0, 0}, {0, 0, 1}, {}, {0, 0, 2}, f.epoch, {42, 2}};
    const Vec3 local{2, 3, 4};
    WorkBudget work(1000);
    const auto check = [&](SteeringEpoch expected, SteeringStatus status) {
        const auto result = resolveSteeringOffset(frame, local, expected, work);
        require(result.status == status && !result.target, "invalid frame yields no target");
    };
    check({{7, 2}, f.epoch.time}, SteeringStatus::incompatibleFrame);
    check({f.epoch.frame, f.epoch.time + 1}, SteeringStatus::staleTarget);
    const auto upHint = frame.upHint;
    frame.upHint = frame.forward * -1;
    check(f.epoch, SteeringStatus::invalidInput);
    frame.upHint = upHint;
    frame.angularVelocity.z = std::numeric_limits<double>::infinity();
    check(f.epoch, SteeringStatus::invalidInput);
    frame.angularVelocity.z = std::numeric_limits<double>::max();
    check(f.epoch, SteeringStatus::numericRange);
    frame.angularVelocity.z = 2;
    auto resolved = resolveSteeringOffset(frame, local, f.epoch, work);
    require(resolved.target && resolved.target->motion, "fresh instantaneous target");
    const auto target = resolved.target->view();
    f.terms[0] = {steeringAlgorithms::seek, target.position, 1, target.motion};
    status(f.evaluate(work), SteeringStatus::ready);
    ++f.epoch.time;
    status(f.evaluate(work), SteeringStatus::staleTarget);
    --f.epoch.time;
    for (const auto key : {steeringAlgorithms::pursue, steeringAlgorithms::evade}) {
        f.terms[0].strategy = key;
        status(f.evaluate(work), SteeringStatus::predictionHorizonExceeded);
    }
    f.settings.prediction->maximumPredictionTime = 0;
    status(f.evaluate(work), SteeringStatus::ready);
    ++resolved.target->motion->validUntil;
    status(f.evaluate(work), SteeringStatus::invalidInput);
}
void composition() {
    Fixture f;
    WorkBudget work(1000);
    f.motion.velocity = {2, 0, 0};
    std::array<SteeringTerm, 2> pair{{{steeringAlgorithms::flee, {1, 0, 0}, 1},
                                      {steeringAlgorithms::matchVelocity, {}, 1, &f.motion}}};
    const auto result =
        f.registry.evaluate(pair, f.observed, 1, f.settings, work, f.memory, f.epoch);
    require(result.velocity && *result.velocity == Vec3{},
            "opposed flee/matching preferences can cancel, no safety guarantee");
    const auto before = f.observed;
    const auto first = f.evaluate(work);
    f.motion.velocity = {0, 0, 2};
    ++f.motion.observation.revision;
    const auto second = f.evaluate(work);
    require(first.velocity && second.velocity && first.velocity != second.velocity
                && f.observed == before && first.epoch == f.epoch && second.epoch == f.epoch,
            "per-call target changes produce independent values without physical effects/history");
    f.motion.velocity = {2, 0, 0};
    --f.motion.observation.revision;
    require(f.evaluate(work).velocity == first.velocity,
            "restored explicit input reproduces preference");
    f.terms[0] = {steeringAlgorithms::seek, {0, 0, 10}, 1};
    require(near(*f.evaluate(work).velocity, {0, 0, 2}),
            "static planar terms still share the same registry");
    f.terms[0].target = {1, 1, 1};
    require(near(*f.evaluate(work).velocity, *Vec3{1, 1, 1}.unit() * 2),
            "same contract supports spatial directions");
}
void validity() {
    Fixture f;
    WorkBudget work(10000);
    f.terms[0].strategy = steeringAlgorithms::matchVelocity;
    f.terms[0].motion = nullptr;
    status(f.evaluate(work), SteeringStatus::missingTargetMotion);
    f.terms[0].motion = &f.motion;
    status(f.registry.evaluate(f.terms, f.observed, 1, f.settings, work, f.memory),
           SteeringStatus::invalidInput);
    auto changed = f.motion;
    changed.frame.revision = 2;
    f.terms[0].motion = &changed;
    status(f.evaluate(work), SteeringStatus::incompatibleFrame);
    changed = f.motion;
    changed.sampledAt = 2.5;
    status(f.evaluate(work), SteeringStatus::staleTarget);
    changed = f.motion;
    changed.validUntil = 1.5;
    status(f.evaluate(work), SteeringStatus::staleTarget);
    changed = f.motion;
    changed.validUntil = 2;
    status(f.evaluate(work), SteeringStatus::ready);
    changed.observation = {};
    status(f.evaluate(work), SteeringStatus::invalidInput);
    changed = f.motion;
    changed.velocity.x = std::numeric_limits<double>::infinity();
    status(f.evaluate(work), SteeringStatus::invalidInput);
    f.terms[0].motion = &f.motion;
    f.terms[0].strategy = steeringAlgorithms::pursue;
    f.settings.prediction.reset();
    status(f.evaluate(work), SteeringStatus::invalidSettings);
    f.settings.prediction = SteeringPredictionSettings{-1};
    status(f.evaluate(work), SteeringStatus::invalidSettings);
    f.settings.prediction = SteeringPredictionSettings{1};
    f.terms[0].strategy = steeringAlgorithms::flee;
    f.settings.flee.reset();
    status(f.evaluate(work), SteeringStatus::invalidSettings);
    std::array<SteeringTerm, 2> pair{{{steeringAlgorithms::seek, {10, 0, 0}, 1}, f.terms[0]}};
    pair[1].weight = 0;
    status(f.registry.evaluate(pair, f.observed, 1, f.settings, work, f.memory, f.epoch),
           SteeringStatus::invalidSettings);
    f.settings.flee = FleeSettings{5};
    changed = f.motion;
    changed.frame.revision = 2;
    pair[1].motion = &changed;
    status(f.registry.evaluate(pair, f.observed, 1, f.settings, work, f.memory, f.epoch),
           SteeringStatus::incompatibleFrame);
    f.terms[0] = {
        steeringAlgorithms::pursue, {std::numeric_limits<double>::max(), 0, 0}, 1, &f.motion};
    f.motion.velocity = {std::numeric_limits<double>::max(), 0, 0};
    status(f.evaluate(work), SteeringStatus::numericRange);
    f.epoch.frame = {};
    status(f.evaluate(work), SteeringStatus::invalidInput);
}
void trailGeometry() {
    const SteeringEpoch epoch{{7, 1}, 4};
    const SourceRevision revision{42, 3};
    std::array samples{SteeringTrailSample{{-2, 0, 0}, 1},
                       SteeringTrailSample{{0, 0, 0}, 2},
                       SteeringTrailSample{{0, 0, 2}, 3},
                       SteeringTrailSample{{0, 0, 2}, 4}};
    SteeringTrailObservation trail{samples, epoch.frame, revision, 2};
    WorkBudget work(20);
    const auto check = [&](double lag, Vec3 position, Vec3 velocity) {
        const auto result = resolveSteeringTrail(trail, epoch, {lag, 3, 2, 4}, work);
        require(result.status == SteeringStatus::ready && result.target && result.target->motion
                    && near(result.target->position, position)
                    && near(result.target->motion->velocity, velocity)
                    && result.target->motion->timeModel == SteeringTargetTimeModel::instantaneous
                    && result.target->motion->frame == epoch.frame
                    && result.target->motion->observation == revision
                    && result.target->motion->sampledAt == epoch.time
                    && result.target->motion->validUntil == epoch.time,
                "the owned point follows chronological arclength and carries a fresh epoch");
    };
    check(1, {0, 0, 1}, {0, 0, 2});
    check(2, {}, {0, 0, 2});
    check(3, {-1, 0, 0}, {2, 0, 0});
    trail.advanceSpeed = 0;
    check(4, {-2, 0, 0}, {});
    require(work.used() == work.limit(), "one base and one credit per sample");

    const auto tiny = std::numeric_limits<double>::denorm_min();
    const std::array shortSegment{SteeringTrailSample{{}, 3},
                                  SteeringTrailSample{{tiny, tiny, 0}, 4}};
    trail.samples = shortSegment;
    trail.advanceSpeed = 1;
    WorkBudget shortWork(3);
    const auto shortTarget = resolveSteeringTrail(trail, epoch, {tiny, 1, 1, 2}, shortWork);
    const auto diagonal = std::sqrt(.5);
    require(shortTarget.target && shortTarget.target->motion
                && near(shortTarget.target->motion->velocity, {diagonal, diagonal, 0}),
            "a subnormal segment still has a unit tangent at the requested speed");
}

void trailContracts() {
    const SteeringEpoch epoch{{7, 1}, 4};
    std::array samples{SteeringTrailSample{{0, 0, 0}, 1},
                       SteeringTrailSample{{1, 0, 0}, 2},
                       SteeringTrailSample{{2, 0, 0}, 4}};
    SteeringTrailObservation trail{samples, epoch.frame, {42, 1}, 1};
    const SteeringTrailSettings limits{.5, 3, 1, 3};
    WorkBudget work(100);
    const auto rejected = [&](SteeringStatus expected, const SteeringTrailSettings& settings) {
        const auto result = resolveSteeringTrail(trail, epoch, settings, work);
        require(result.status == expected && !result.target, "typed failure without a target");
    };
    rejected(SteeringStatus::invalidSettings, {0, 3, 1, 3});
    rejected(SteeringStatus::trailSampleLimit, {.5, 3, 1, 2});
    rejected(SteeringStatus::staleTarget, {.5, 2, 1, 3});
    rejected(SteeringStatus::insufficientTrail, {3, 3, 1, 3});
    rejected(SteeringStatus::discontinuousTrail, {.5, 3, .75, 3});
    trail.samples = std::span{samples}.last(1);
    rejected(SteeringStatus::insufficientTrail, limits);
    trail.samples = samples;
    ++trail.frame.revision;
    rejected(SteeringStatus::incompatibleFrame, limits);
    trail.frame = epoch.frame;
    samples.back().time = 3;
    rejected(SteeringStatus::staleTarget, limits);
    samples.back().time = epoch.time;
    samples.front().time = samples[1].time;
    rejected(SteeringStatus::invalidInput, limits);
    samples.front().time = 1;
    samples.front().position.x = -std::numeric_limits<double>::max();
    samples[1].position.x = std::numeric_limits<double>::max();
    rejected(SteeringStatus::numericRange, {.5, 3, std::numeric_limits<double>::max(), 3});
    samples.front().position = samples[1].position = samples.back().position;
    trail.advanceSpeed = 0;
    rejected(SteeringStatus::insufficientTrail, limits);

    WorkBudget shortGrant(3);
    const auto capped = resolveSteeringTrail(trail, epoch, limits, shortGrant);
    require(capped.status == SteeringStatus::workLimit && !capped.target && shortGrant.exhausted()
                && shortGrant.used() == 1,
            "a short grant cannot start scanning the borrowed samples");
}

void regionSelection() {
    const Vec3 position{10, 20, 30};
    const SteeringEpoch epoch{{7, 1}, 2};
    const SourceRevision revision{44, 2};
    std::array candidates{Vec3{12, 20, 30}, Vec3{10, 20, 39}, Vec3{8, 20, 30}};
    SteeringRegionObservation region{position, PointRelation::outside, candidates, epoch, revision};
    WorkBudget work(8);
    const auto first = resolveSteeringRegion(region, position, epoch, work);
    require(first.status == SteeringStatus::ready && first.target && first.target->motion
                && first.target->position == candidates.back() && work.used() == 4
                && first.target->motion->observation == revision
                && first.target->motion->frame == epoch.frame
                && first.target->motion->sampledAt == epoch.time
                && first.target->motion->validUntil == epoch.time
                && first.target->motion->velocity == Vec3{}
                && first.target->motion->timeModel == SteeringTargetTimeModel::instantaneous,
            "choose the nearest point with a coordinate tie break and current provenance");
    std::swap(candidates.front(), candidates.back());
    const auto reordered = resolveSteeringRegion(region, position, epoch, work);
    require(reordered.target && reordered.target->position == first.target->position,
            "candidate order cannot change the equal-distance result");
    candidates.front() = {};
    require(first.target->position == Vec3{8, 20, 30}, "the target owns the selected point");
    region.relation = PointRelation::inside;
    region.candidates = {};
    WorkBudget one(1);
    const auto stay = resolveSteeringRegion(region, position, epoch, one);
    require(stay.target && stay.target->position == position && one.used() == 1,
            "an acceptable observed position needs no candidates");
}

void regionContracts() {
    const SteeringEpoch epoch{{7, 1}, 2};
    std::array candidates{Vec3{1, 0, 0}, Vec3{2, 0, 0}};
    const SteeringRegionObservation region{{}, PointRelation::outside, candidates, epoch, {44, 2}};
    WorkBudget work(20);
    const auto reject = [](const SteeringRegionResult& result, SteeringStatus status) {
        require(result.status == status && !result.target, "a failed query exposes no target");
    };
    reject(resolveSteeringRegion(region, {}, {{7, 2}, 2}, work), SteeringStatus::incompatibleFrame);
    reject(resolveSteeringRegion(region, {}, {epoch.frame, 3}, work), SteeringStatus::staleTarget);
    reject(resolveSteeringRegion(region, {1, 0, 0}, epoch, work), SteeringStatus::staleTarget);
    auto invalid = region;
    invalid.relation = PointRelation::invalid;
    reject(resolveSteeringRegion(invalid, {}, epoch, work), SteeringStatus::invalidInput);
    invalid = region;
    invalid.revision = {};
    reject(resolveSteeringRegion(invalid, {}, epoch, work), SteeringStatus::invalidInput);
    invalid = region;
    invalid.candidates = {};
    reject(resolveSteeringRegion(invalid, {}, epoch, work), SteeringStatus::missingRegionCandidate);

    WorkBudget shortGrant(2);
    reject(resolveSteeringRegion(region, {}, epoch, shortGrant), SteeringStatus::workLimit);
    require(shortGrant.exhausted(), "a prefix cannot stand in for the full list");
    candidates.back().x = std::numeric_limits<double>::infinity();
    reject(resolveSteeringRegion(region, {}, epoch, work), SteeringStatus::invalidInput);
    const auto largest = std::numeric_limits<double>::max();
    candidates.back().x = largest;
    invalid = region;
    invalid.position.x = -largest;
    reject(resolveSteeringRegion(invalid, invalid.position, epoch, work),
           SteeringStatus::numericRange);
}

void resources() {
    Fixture f;
    WorkBudget work(1000);
    const auto result = f.evaluate(work);
    status(result, SteeringStatus::ready);
    require(result.statistics.work > 0 && f.memory.allocations == 0
                && result.statistics.peakBytes == 0,
            "kinematic builtins borrow observations without per-call heap");
    std::printf(
        "target resources work=%llu term_bytes=%zu settings_bytes=%zu motion_bytes=%zu input_bytes=%zu peak=%zu allocations=%zu\n",
        static_cast<unsigned long long>(result.statistics.work),
        sizeof(SteeringTerm),
        sizeof(SteeringSettings),
        sizeof(SteeringTargetMotion),
        sizeof(SteeringInput),
        result.statistics.peakBytes,
        f.memory.allocations);
    for (std::uint64_t cap = 0; cap < result.statistics.work; ++cap) {
        WorkBudget limited(cap);
        status(f.evaluate(limited), SteeringStatus::workLimit);
        require(limited.used() <= cap, "validation/calculation never renews credits");
    }
    WorkBudget exact(result.statistics.work);
    status(f.evaluate(exact), SteeringStatus::ready);
    unsigned validations{}, calculations{};
    require(f.registry.add(
                "host.checked",
                [&](auto&, auto&, auto&) {
                    ++calculations;
                    return SteeringVelocity{SteeringStatus::ready, Vec3{}};
                },
                [&](auto&, auto&, auto& context) {
                    ++validations;
                    std::pmr::vector<int> scratch(&context.memory);
                    scratch.resize(8);
                    return SteeringStatus::ready;
                }),
            "typed extension with bounded validator");
    std::array<SteeringTerm, 2> pair{
        {{steeringAlgorithms::seek, {10, 0, 0}, 1}, {"host.checked", {}, 0}}};
    auto checked = f.registry.evaluate(pair, f.observed, 1, f.settings, work, f.memory, f.epoch);
    status(checked, SteeringStatus::ready);
    require(validations == 1 && calculations == 0 && checked.statistics.peakBytes > 0
                && f.memory.live == 0,
            "zero weight validates extension, never computes it, scratch is retired");
    f.settings.maximumScratchBytes = 0;
    status(f.registry.evaluate(pair, f.observed, 1, f.settings, work, f.memory, f.epoch),
           SteeringStatus::memoryLimit);
    f.settings.maximumScratchBytes = 8192;
    f.memory.refuse = true;
    status(f.registry.evaluate(pair, f.observed, 1, f.settings, work, f.memory, f.epoch),
           SteeringStatus::allocationFailure);
    f.memory.refuse = false;
    require(f.registry.add(
                "host.ignored",
                [](auto&, auto&, auto&) { return SteeringVelocity{SteeringStatus::ready, Vec3{}}; },
                [](auto&, auto&, auto& context) {
                    static_cast<void>(context.work.consume(context.work.limit()));
                    return SteeringStatus::ready;
                }),
            "validator credit fault fixture");
    pair[1].strategy = "host.ignored";
    WorkBudget tiny(4);
    status(f.registry.evaluate(pair, f.observed, 1, f.settings, tiny, f.memory, f.epoch),
           SteeringStatus::workLimit);
    require(f.memory.live == 0, "no validation workspace retained on failures");
    require(f.registry.add(
                "host.reentry",
                [](auto&, auto&, auto&) { return SteeringVelocity{SteeringStatus::ready, Vec3{}}; },
                [&](auto&, auto&, auto& context) {
                    static_cast<void>(f.registry.evaluate(
                        f.terms, f.observed, 1, f.settings, context.work, context.memory, f.epoch));
                    return SteeringStatus::ready;
                }),
            "reentrant validator fixture");
    pair[1].strategy = "host.reentry";
    status(f.registry.evaluate(pair, f.observed, 1, f.settings, work, f.memory, f.epoch),
           SteeringStatus::invalidInput);
    require(
        f.registry.add(
            "host.throw",
            [](auto&, auto&, auto&) { return SteeringVelocity{SteeringStatus::ready, Vec3{}}; },
            [](auto&, auto&, auto&) -> SteeringStatus { throw std::runtime_error("validator"); }),
        "throwing validator fixture");
    pair[1].strategy = "host.throw";
    status(f.registry.evaluate(pair, f.observed, 1, f.settings, work, f.memory, f.epoch),
           SteeringStatus::callbackFailure);
}
}
namespace {
void wanderSampling() {
    constexpr double turn = .15;
    for (const auto normal : {std::optional{Vec3{0, 2, 0}}, std::optional<Vec3>{}}) {
        WorkBudget work(128);
        SteeringExplorationSample sample{0, 0};
        Vec3 heading{1, 0, 0};
        bool turnedOutOfPlane = false;
        for (unsigned step = 0; step < 32; ++step) {
            WorkBudget replay(2);
            const auto target = proposeSteeringWander(heading, normal, {2, turn}, sample, work);
            const auto again = proposeSteeringWander(heading, normal, {2, turn}, sample, replay);
            require(target.status == SteeringStatus::ready && target.target && again.target
                        && target.target->direction == again.target->direction
                        && target.target->speed == 2
                        && target.nextOffset == sample.offset + (normal ? 1 : 2),
                    "deterministic bounded heading and draw count");
            const auto direction = target.target->direction;
            require(std::abs(direction.length() - 1) < 1e-12
                        && dot(*heading.unit(), direction) >= std::cos(turn) - 1e-12
                        && (!normal || direction.y == 0),
                    "heading stays in the configured angular bound and plane");
            turnedOutOfPlane = turnedOutOfPlane || std::abs(direction.y) > 1e-6;
            sample.offset = target.nextOffset;
            heading = direction;
        }
        require(work.used() == sample.offset && (normal || turnedOutOfPlane),
                "spatial wander does not silently project onto a plane");
    }
    WorkBudget work(4), insufficient(1);
    const auto refused = proposeSteeringWander({1, 0, 0}, {}, {1, .2}, {0, 4}, insufficient);
    const auto noDirection = proposeSteeringWander({0, 2, 0}, Vec3{0, 1, 0}, {1, .2}, {0, 4}, work);
    const auto fixed = proposeSteeringWander({1, 1, 0}, Vec3{0, 1, 0}, {1, 0}, {0, 4}, work);
    const auto overflow = proposeSteeringWander(
        {1, 0, 0}, {}, {1, .2}, {0, std::numeric_limits<std::uint64_t>::max() - 1}, work);
    require(refused.status == SteeringStatus::workLimit && !refused.target
                && refused.nextOffset == 4 && insufficient.used() == 0
                && noDirection.status == SteeringStatus::undefinedDirection && fixed.target
                && fixed.target->direction == Vec3{1, 0, 0}
                && overflow.status == SteeringStatus::numericRange && work.used() == 1,
            "planar projection, zero turn, atomic work reservation and offset limit");
}

void randomPointSampling() {
    const SteeringEpoch epoch{{5, 1}, 10};
    std::array points{Vec3{1, 0, 0}, Vec3{2, 0, 0}, Vec3{3, 0, 0}};
    SteeringDestinationSet destinations{points, epoch, {6, 1}};
    WorkBudget work(16);
    for (std::uint64_t offset = 0; offset < points.size(); ++offset) {
        const auto choice = selectSteeringRandomPoint(destinations, epoch, {17, offset}, work);
        require(choice.status == SteeringStatus::ready && choice.target
                    && choice.target->index == offset
                    && choice.target->observation.position == points[offset]
                    && choice.target->observation.motion
                    && choice.target->observation.motion->sampledAt == epoch.time
                    && choice.target->observation.motion->observation == destinations.revision
                    && choice.nextOffset == offset + 1,
                "known sequence, exact target provenance and deterministic draw count");
    }
    constexpr auto zeroFirstWordSeed = UINT64_C(0x61c8864680b583eb);
    WorkBudget single(1);
    const auto rejected =
        selectSteeringRandomPoint(destinations, epoch, {zeroFirstWordSeed, 0}, single);
    const auto retry = selectSteeringRandomPoint(destinations, epoch, {zeroFirstWordSeed, 0}, work);
    require(rejected.status == SteeringStatus::workLimit && !rejected.target
                && rejected.nextOffset == 0 && single.used() == 1 && retry.target
                && retry.nextOffset == 2 && work.used() == 5,
            "modulo rejection is charged and never returns partial progress");
    const auto stale = selectSteeringRandomPoint(destinations, {epoch.frame, 11}, {17, 0}, work);
    points.front().x = std::numeric_limits<double>::quiet_NaN();
    const auto malformed = selectSteeringRandomPoint(destinations, epoch, {17, 0}, work);
    const auto other = selectSteeringRandomPoint(destinations, epoch, {17, 1}, work);
    destinations.points = {};
    const auto empty = selectSteeringRandomPoint(destinations, epoch, {17, 0}, work);
    require(stale.status == SteeringStatus::staleTarget && !stale.target
                && malformed.status == SteeringStatus::invalidInput && malformed.nextOffset == 0
                && other.target && other.target->index == 1
                && empty.status == SteeringStatus::missingRegionCandidate && work.used() == 7,
            "stale, selected malformed and empty input are explicit");
}
struct NeighborhoodFixture {
    static constexpr SourceRevision frame{130, 1};
    rgn_tests::TrackingResource memory;
    WorkBudget work{10000};
    std::uint64_t revision{};

    static NeighborObservation
    actor(std::uint64_t id,
          Vec3 position,
          Vec3 velocity = {},
          NeighborKnowledge knowledge = NeighborKnowledge::linearVelocity) {
        const Vec3 half{.125, .125, .125};
        return {{{id}, {132, 1}, 1, 2, {position, velocity, {}, 0}, {}},
                *Aabb::fromCorners(position - half, position + half),
                knowledge,
                {}};
    }
    AvoidancePopulation make(std::span<const NeighborObservation> actors,
                             Vec3 halfCoverage = {8, 8, 8}) {
        auto built = NeighborPopulationBuilder().observations(actors).build(
            {{131, ++revision}, frame, 2, 2, Aabb::fromCorners(halfCoverage * -1, halfCoverage)},
            {8, 2, 8192},
            work,
            memory);
        require(bool(built.source), "physical snapshot ready");
        auto prepared = AvoidancePopulation::prepare(
            std::move(built.source), {1, 2, 1, 0, {0, 1, 0}, 0, 0, 0}, work);
        require(prepared.population.has_value(), "bounded body envelopes");
        return std::move(*prepared.population);
    }
};

void flockPreferences() {
    NeighborhoodFixture f;
    const std::array actors{f.actor(1, {}),
                            f.actor(2, {1, 0, 0}, {0, 0, 2}),
                            f.actor(3, {0, 1, 0}, {9, 9, 9}, NeighborKnowledge::positionOnly),
                            f.actor(4, {-1, 0, 0}, {-9, -9, -9})};
    const auto snapshot = f.make(actors);
    const std::array<std::uint64_t, 4> groups{1, 1, 1, 2};
    const FlockMembership membership{snapshot.source()->description().revision, groups};
    const FlockSettings settings{{2, 1}, {2, 2}, {2, 1}, 2, 4};
    std::array<std::size_t, 3> scratch{};
    const auto allocations = f.memory.allocations;
    const auto result = evaluateFlock(
        snapshot, 0, actors[0].observation, f.frame, membership, settings, scratch, f.work);
    require(result.status == NeighborStatus::ready && result.preferences && result.candidates == 3
                && result.work > result.candidates && f.memory.allocations == allocations,
            "bounded query and aggregation leave snapshot memory unchanged");
    const auto& p = *result.preferences;
    require(p.separation && near(*p.separation, {-.5, -.5, 0}) && p.cohesion
                && near(*p.cohesion, {1, 1, 0}) && p.alignment && near(*p.alignment, {0, 0, 2})
                && p.velocity && near(*p.velocity, {.375, .375, .5}),
            "all axes compose and exclude nonmembers and unknown velocities");

    const std::array symmetric{actors[0], actors[1], f.actor(5, {-1, 0, 0}, {0, 0, -2})};
    const auto sym = f.make(symmetric);
    const std::array<std::uint64_t, 3> sameGroup{1, 1, 1};
    const auto centered = evaluateFlock(sym,
                                        0,
                                        symmetric[0].observation,
                                        f.frame,
                                        {sym.source()->description().revision, sameGroup},
                                        settings,
                                        scratch,
                                        f.work);
    require(centered.preferences && centered.preferences->velocity == Vec3{},
            "opposing contributions cancel");
    const std::array solitary{actors[0], f.actor(6, {}, {}, NeighborKnowledge::positionOnly)};
    const auto colocated = f.make(solitary);
    const std::array<std::uint64_t, 2> together{1, 1}, alone{1, 2};
    const auto revision = colocated.source()->description().revision;
    auto independent = settings;
    independent.cohesion.weight = 0;
    const auto coincident = evaluateFlock(colocated,
                                          0,
                                          solitary[0].observation,
                                          f.frame,
                                          {revision, together},
                                          independent,
                                          scratch,
                                          f.work);
    const auto empty = evaluateFlock(colocated,
                                     0,
                                     solitary[0].observation,
                                     f.frame,
                                     {revision, alone},
                                     settings,
                                     scratch,
                                     f.work);
    require(coincident.preferences && !coincident.preferences->velocity && empty.preferences
                && !empty.preferences->velocity,
            "no direction is invented for coincident bodies or an empty group");
}

void flockLimits() {
    NeighborhoodFixture f;
    std::array actors{f.actor(1, {}), f.actor(2, {1.875, 0, 0})};
    actors.back().envelope = *Aabb::fromCorners({2.25, -.125, -.125}, {2.5, .125, .125});
    const auto snapshot = f.make(actors);
    const auto narrow = f.make(actors, {2, 2, 2});
    const std::array<std::uint64_t, 2> groups{1, 1};
    const FlockMembership membership{snapshot.source()->description().revision, groups};
    const FlockSettings settings{{0, 0}, {2, 1}, {0, 0}, 0, 2};
    std::array<std::size_t, 1> scratch{};
    const auto& self = actors[0].observation;
    const auto result =
        evaluateFlock(snapshot, 0, self, f.frame, membership, settings, scratch, f.work);
    require(result.preferences && result.preferences->velocity == Vec3{1.875, 0, 0},
            "off-center envelope is queried using the prepared hull bound");
    const auto covered = evaluateFlock(narrow,
                                       0,
                                       self,
                                       f.frame,
                                       {narrow.source()->description().revision, groups},
                                       settings,
                                       scratch,
                                       f.work);
    const auto capacity =
        evaluateFlock(snapshot, 0, self, f.frame, membership, settings, {}, f.work);
    WorkBudget shortWork(result.work - 1);
    const auto exhausted =
        evaluateFlock(snapshot, 0, self, f.frame, membership, settings, scratch, shortWork);
    auto staleSelf = self;
    ++staleSelf.version;
    const auto stale =
        evaluateFlock(snapshot, 0, staleSelf, f.frame, membership, settings, scratch, f.work);
    const auto staleGroup = evaluateFlock(snapshot,
                                          0,
                                          self,
                                          f.frame,
                                          {narrow.source()->description().revision, groups},
                                          settings,
                                          scratch,
                                          f.work);
    require(covered.status == NeighborStatus::missingCoverage && !covered.preferences
                && capacity.status == NeighborStatus::outputLimit && !capacity.preferences
                && capacity.candidates == 1 && exhausted.status == NeighborStatus::workLimit
                && !exhausted.preferences && stale.status == NeighborStatus::stale
                && !stale.preferences && staleGroup.status == NeighborStatus::stale
                && !staleGroup.preferences,
            "missing evidence, index storage and work never return partial steering");
    std::printf("flock candidates=%zu scratch=%zu work=%llu\n",
                result.candidates,
                sizeof(scratch),
                static_cast<unsigned long long>(result.work));
}
void formationCenter() {
    NeighborhoodFixture f;
    const std::array actors{f.actor(1, {}),
                            f.actor(2, {4, 2, -2}, {2, 0, 1}),
                            f.actor(3, {6, 4, 2}, {4, 0, 1}, NeighborKnowledge::positionOnly)};
    const auto snapshot = f.make(actors);
    const auto& source = *snapshot.source();
    const FormationEpoch expected{{f.frame, 2}, {137, 1}};
    const std::array<std::size_t, 2> roster{0, 1}, reversed{1, 0}, unknown{0, 2};
    const FormationMembers members{expected.formation, source.description().revision, roster};
    const auto allocations = f.memory.allocations;
    WorkBudget work(3);
    const auto center = resolveFormationCenter(source, members, expected, work);
    require(center.status == SteeringStatus::ready && center.target && center.target->motion
                && center.target->position == Vec3{2, 1, -1}
                && center.target->motion->velocity == Vec3{1, 0, .5}
                && center.target->motion->observation == expected.formation
                && center.target->motion->timeModel == SteeringTargetTimeModel::instantaneous
                && work.used() == 3 && f.memory.allocations == allocations,
            "centroid only includes the declared roster and retains no snapshot storage");
    WorkBudget limited(2);
    const auto shortResult = resolveFormationCenter(source, members, expected, limited);
    const auto missing = resolveFormationCenter(
        source, {members.formation, members.population, {}}, expected, f.work);
    const auto malformed = resolveFormationCenter(
        source, {members.formation, members.population, reversed}, expected, f.work);
    const auto unknownVelocity = resolveFormationCenter(
        source, {members.formation, members.population, unknown}, expected, f.work);
    require(shortResult.status == SteeringStatus::workLimit && !shortResult.target
                && missing.status == SteeringStatus::missingFormationTarget && !missing.target
                && malformed.status == SteeringStatus::invalidInput && !malformed.target
                && unknownVelocity.status == SteeringStatus::missingTargetMotion
                && !unknownVelocity.target,
            "incomplete roster, ordering and motion never publish a partial centroid");
}

void formationSlots() {
    const FormationEpoch expected{{{130, 1}, 2}, {137, 1}};
    SteeringFrameObservation frame{{10, 2, 0},
                                   {1, 0, 0},
                                   {0, 1, 0},
                                   {1, 0, 3},
                                   {0, 2, 0},
                                   expected.steering,
                                   expected.formation};
    const FormationSlot slot{1, {2, 1, 0}};
    WorkBudget work(4);
    const auto direct = resolveFormationSlot(frame, slot, expected.formation, expected, work);
    frame.forward = {0, 0, 1};
    const auto rotated = resolveFormationSlot(frame, slot, expected.formation, expected, work);
    require(direct.target && direct.target->motion && direct.target->position == Vec3{12, 2, -1}
                && direct.target->motion->velocity == Vec3{-1, 0, -1} && rotated.target
                && rotated.target->motion && rotated.target->position == Vec3{11, 2, 2}
                && rotated.target->motion->velocity == Vec3{5, 0, 1} && work.used() == 4,
            "rotating slot rotates its offset and adds the tangential velocity");
    frame.upHint = frame.forward;
    WorkBudget invalidWork(2), insufficient(1);
    require(
        resolveFormationSlot(frame, slot, expected.formation, expected, invalidWork).status
                == SteeringStatus::invalidInput
            && resolveFormationSlot(frame, slot, expected.formation, expected, insufficient).status
                   == SteeringStatus::workLimit,
        "invalid basis and exhausted geometry work refuse a fixed slot");
}

void formationRevisions() {
    NeighborhoodFixture f;
    const std::array actors{f.actor(1, {}), f.actor(2, {4, 0, 0})};
    const auto snapshot = f.make(actors);
    const auto& source = *snapshot.source();
    const FormationEpoch first{{f.frame, 2}, {137, 1}}, current{first.steering, {137, 2}};
    SteeringFrameObservation frame{
        {10, 2, 0}, {0, 0, 1}, {0, 1, 0}, {1, 0, 3}, {0, 2, 0}, first.steering, first.formation};
    const std::array oldSlots{FormationSlot{1, {2, 1, 0}}, FormationSlot{}};
    const std::array newSlots{FormationSlot{2, {-1, 0, 0}}, FormationSlot{}};
    const auto revision = source.description().revision;
    const FormationAssignments previous{first.formation, revision, oldSlots};
    const FormationAssignments next{current.formation, revision, newSlots};
    const auto old = resolveAssignedFormationSlot(source, frame, previous, 0, {1}, first, f.work);
    const auto staleFrame =
        resolveAssignedFormationSlot(source, frame, next, 0, {1}, current, f.work);
    frame.revision = current.formation;
    const auto staleMap =
        resolveAssignedFormationSlot(source, frame, previous, 0, {1}, current, f.work);
    const auto wrongBody =
        resolveAssignedFormationSlot(source, frame, next, 0, {2}, current, f.work);
    const auto noSlot = resolveAssignedFormationSlot(source, frame, next, 1, {2}, current, f.work);
    WorkBudget work(3);
    const auto reassigned =
        resolveAssignedFormationSlot(source, frame, next, 0, {1}, current, work);
    const FormationMemberAssignment entry{
        next.formation, revision, newSlots.size(), newSlots.front()};
    WorkBudget directWork(3);
    const auto direct =
        resolveAssignedFormationMember(source, frame, entry, 0, {1}, current, directWork);
    auto wrongCount = entry;
    ++wrongCount.count;
    const auto mismatch =
        resolveAssignedFormationMember(source, frame, wrongCount, 0, {1}, current, f.work);
    const std::array<std::size_t, 1> roster{0};
    const auto staleTime = resolveFormationCenter(
        source, {current.formation, revision, roster}, {{f.frame, 3}, current.formation}, f.work);
    const auto differentFrame = resolveFormationCenter(
        source, {current.formation, revision, roster}, {{{99, 1}, 2}, current.formation}, f.work);
    require(old.target && old.target->position == Vec3{11, 2, 2}
                && staleFrame.status == SteeringStatus::staleTarget && !staleFrame.target
                && staleMap.status == SteeringStatus::staleTarget && !staleMap.target
                && wrongBody.status == SteeringStatus::staleTarget && !wrongBody.target
                && noSlot.status == SteeringStatus::missingFormationTarget && !noSlot.target
                && reassigned.target && reassigned.target->motion
                && reassigned.target->position == Vec3{10, 2, -1}
                && reassigned.target->motion->observation == current.formation && work.used() == 3
                && direct.target && direct.target->motion
                && direct.target->position == reassigned.target->position
                && direct.target->motion->velocity == reassigned.target->motion->velocity
                && direct.target->motion->observation == current.formation
                && directWork.used() == work.used()
                && mismatch.status == SteeringStatus::invalidInput && !mismatch.target
                && staleTime.status == SteeringStatus::staleTarget
                && differentFrame.status == SteeringStatus::incompatibleFrame,
            "only a current snapshot, frame and assignment resolve the body slot");
    std::printf("formation assignment work=%llu\n", static_cast<unsigned long long>(work.used()));
}
void freeFormationSlots() {
    NeighborhoodFixture f;
    const std::array actors{f.actor(1, {}), f.actor(2, {0, 0, 2}), f.actor(3, {2.5, 0, 0})};
    const auto snapshot = f.make(actors);
    const auto& source = *snapshot.source();
    const auto population = source.description().revision;
    const FormationEpoch epoch{{f.frame, 2}, {137, 1}};
    SteeringFrameObservation frame{
        {}, {1, 0, 0}, {0, 1, 0}, {.5, 0, 0}, {}, epoch.steering, epoch.formation};
    const std::array slots{
        FormationSlot{10, {2, 0, 0}}, FormationSlot{20, {4, 0, 0}}, FormationSlot{30, {6, 0, 0}}};
    std::array<FormationSlot, actors.size()> assignments{};
    FormationPlacementRequest request{
        epoch, {epoch.formation, population, assignments}, slots, 0, actors[0].observation, .25};
    const auto allocations = f.memory.allocations;
    const auto first = selectFreeFormationSlot(source, frame, request, f.work);
    require(first.status == NeighborStatus::ready && first.placement && first.placement->slot == 20
                && first.placement->target.position == Vec3{4, 0, 0}
                && first.placement->target.motion
                && first.placement->target.motion->velocity == frame.linearVelocity
                && first.placement->matches(epoch, population, request.observed)
                && f.memory.allocations == allocations,
            "a touching envelope is occupied and the next free slot carries the frame motion");

    request.bodyIndex = 1;
    request.observed = actors[1].observation;
    const auto contender = selectFreeFormationSlot(source, frame, request, f.work);
    require(contender.placement && contender.placement->slot == 20,
            "read-only choices can contend before serialized assignment");
    assignments[0] = slots[1];
    ++request.epoch.formation.revision;
    request.assignments.formation = request.epoch.formation;
    require(!contender.placement->matches(request.epoch, population, request.observed)
                && selectFreeFormationSlot(source, frame, request, f.work).status
                       == NeighborStatus::stale,
            "the previous offer and old formation frame are stale after an assignment");
    frame.revision = request.epoch.formation;
    const auto next = selectFreeFormationSlot(source, frame, request, f.work);
    require(next.placement && next.placement->slot == 30,
            "selection skips the newly assigned slot after refresh");

    assignments[2] = slots[2];
    ++request.epoch.formation.revision;
    frame.revision = request.assignments.formation = request.epoch.formation;
    const auto full = selectFreeFormationSlot(source, frame, request, f.work);
    require(full.status == NeighborStatus::ready && !full.placement,
            "complete evidence distinguishes saturation from a proof failure");
    const auto narrow = f.make(actors, {2, 2, 2});
    request.assignments.population = narrow.source()->description().revision;
    require(selectFreeFormationSlot(*narrow.source(), frame, request, f.work).status
                    == NeighborStatus::missingCoverage
                && !next.placement->matches(
                    request.epoch, request.assignments.population, request.observed),
            "missing coverage cannot certify saturation");

    request.assignments.population = population;
    ++request.observed.version;
    require(selectFreeFormationSlot(source, frame, request, f.work).status == NeighborStatus::stale,
            "a newer body observation cannot use the previous snapshot");
    request.observed = actors[1].observation;
    const std::array unordered{slots[1], slots[0]};
    request.candidates = unordered;
    require(selectFreeFormationSlot(source, frame, request, f.work).status
                == NeighborStatus::invalidInput,
            "candidate identities must be strictly ordered");
    request.candidates = slots;
    WorkBudget shortWork(3);
    const auto exhausted = selectFreeFormationSlot(source, frame, request, shortWork);
    require(exhausted.status == NeighborStatus::workLimit && !exhausted.placement,
            "work exhaustion cannot certify an unexamined placement");
}

void queueOrder() {
    NeighborhoodFixture f;
    const std::array actors{f.actor(1, {}, {1, 0, 0}),
                            f.actor(2, {2, 0, 0}, {.5, 0, 0}),
                            f.actor(3, {1, 0, 0}),
                            f.actor(4, {4, 0, 0}, {1, 0, 0})};
    const auto snapshot = f.make(actors);
    const auto& source = *snapshot.source();
    const auto population = source.description().revision;
    const std::array<std::size_t, 3> first{3, 1, 0};
    const std::array<std::size_t, 2> second{3, 0}, duplicate{0, 0};
    const QueueOrder initial{{140, 1}, population, first};
    const QueueOrder changed{{140, 2}, population, second};
    QueueObservation observed{actors[0].observation, 2, initial.revision, {f.frame, 2}, {2, 0, 0}};
    const QueueSettings settings{.5, .5, 2, 3, 2};
    WorkBudget work(5);
    const auto following = evaluateQueue(source, initial, observed, settings, work);
    const QueueObservation head{
        actors[3].observation, 0, initial.revision, observed.epoch, observed.forward};
    const auto leading = evaluateQueue(source, initial, head, settings, work);
    WorkBudget linkWork(3);
    const auto followingLink =
        evaluateQueueLink(source,
                          {initial.revision, population, first.size(), first[2], first[1]},
                          observed,
                          settings,
                          linkWork);
    const auto leadingLink =
        evaluateQueueLink(source,
                          {initial.revision, population, first.size(), first[0], actors.size()},
                          head,
                          settings,
                          linkWork);
    require(
        following.status == SteeringStatus::ready && following.preference
            && following.preference->predecessor.value == 2
            && std::abs(following.preference->gap - 1.75) < 1e-12
            && near(std::get<SteeringVelocityTarget>(following.preference->drive.target).velocity,
                    {.875, 0, 0})
            && leading.status == SteeringStatus::ready && !leading.preference
            && followingLink.status == following.status && followingLink.preference
            && followingLink.preference->predecessor.value
                   == following.preference->predecessor.value
            && followingLink.preference->gap == following.preference->gap
            && followingLink.preference->terminalSpeedLimit
                   == following.preference->terminalSpeedLimit
            && std::get<SteeringVelocityTarget>(followingLink.preference->drive.target).velocity
                   == std::get<SteeringVelocityTarget>(following.preference->drive.target).velocity
            && leadingLink.status == leading.status && !leadingLink.preference
            && linkWork.used() == 3,
        "follow the order, ignore a closer outsider and preserve head guidance");
    observed.order = changed.revision;
    observed.rank = 1;
    const auto revised = evaluateQueue(source, changed, observed, settings, work);
    require(revised.preference && revised.preference->predecessor.value == 4
                && near(std::get<SteeringVelocityTarget>(revised.preference->drive.target).velocity,
                        {2.375, 0, 0})
                && work.used() == 5,
            "fresh rank follows the new predecessor using constant work");
    WorkBudget shortWork(1);
    const auto limited = evaluateQueue(source, changed, observed, settings, shortWork);
    const auto stale = evaluateQueue(source, initial, observed, settings, f.work);
    auto newerSelf = observed.self;
    ++newerSelf.version;
    const auto staleSelf =
        evaluateQueue(source,
                      changed,
                      {newerSelf, observed.rank, observed.order, observed.epoch, observed.forward},
                      settings,
                      f.work);
    const auto repeated =
        evaluateQueue(source, {observed.order, population, duplicate}, observed, settings, f.work);
    observed.forward = {-1, 0, 0};
    const auto reversed = evaluateQueue(source, changed, observed, settings, f.work);
    require(limited.status == SteeringStatus::workLimit && !limited.preference
                && stale.status == SteeringStatus::staleTarget && !stale.preference
                && staleSelf.status == SteeringStatus::staleTarget && !staleSelf.preference
                && repeated.status == SteeringStatus::invalidInput && !repeated.preference
                && reversed.status == SteeringStatus::invalidInput && !reversed.preference,
            "reject short work, old order, duplicate link and inconsistent direction");
}

void queueBraking() {
    NeighborhoodFixture f;
    const auto self = f.actor(1, {1024, 0, 0}, {.5, 0, 0});
    const auto stopped = f.actor(2, {1025.25, 0, 0});
    auto moving = f.actor(2, {1025.625, 0, 0}, {.5, 0, 0});
    moving.envelope = *Aabb::fromCorners({1025.375, -.125, -.125}, {1025.75, .125, .125});
    const QueueSettings settings{1, 0, 2, 3, .125};
    const std::array<std::size_t, 2> order{1, 0};
    const QueueObservation observed{self.observation, 1, {140, 1}, {f.frame, 2}, {1, 0, 0}};
    const auto sample = [&](NeighborObservation leader) {
        const std::array actors{self, leader};
        const auto snapshot = f.make(actors, {2048, 8, 8});
        const auto& source = *snapshot.source();
        return evaluateQueue(source,
                             {observed.order, source.description().revision, order},
                             observed,
                             settings,
                             f.work);
    };
    const auto stop = sample(stopped);
    const auto resume = sample(moving);
    require(stop.preference && stop.preference->gap <= 1 && stop.preference->terminalSpeedLimit == 0
                && std::get<SteeringVelocityTarget>(stop.preference->drive.target).velocity
                       == Vec3{}
                && resume.preference && std::abs(resume.preference->gap - 1.25) < 1e-12
                && std::abs(resume.preference->terminalSpeedLimit - .25) < 1e-12
                && near(std::get<SteeringVelocityTarget>(resume.preference->drive.target).velocity,
                        {.25, 0, 0}),
            "gap uses hull faces, stops at minimum and caps restart with braking distance");
    moving.knowledge = NeighborKnowledge::positionOnly;
    const auto unknown = sample(moving);
    require(unknown.status == SteeringStatus::missingTargetMotion && !unknown.preference,
            "missing leader velocity is explicit");
}
void yieldDecisions() {
    NeighborhoodFixture f;
    const std::array actors{f.actor(1, {}), f.actor(2, {4, 0, 0})};
    const auto population = f.make(actors);
    const auto revision = population.source()->description().revision;
    const YieldSettings settings{.125, .5};
    const YieldObservation observation{actors[0].observation, 0, {142, 1}, {f.frame, 2}};
    YieldDirective directive{observation.interaction,
                             revision,
                             {1},
                             {2},
                             *Aabb::fromCorners({3, -.25, -.25}, {4, .25, .25}),
                             YieldMode::approach,
                             false,
                             Vec3{1, 0, 0}};
    WorkBudget work(4);
    const auto approach = evaluateYield(population, directive, observation, settings, work);
    directive.mode = YieldMode::giveWay;
    directive.waitingPoint = Vec3{0, 0, 1};
    const auto refuge = evaluateYield(population, directive, observation, settings, work);
    directive.waitingPoint = Vec3{};
    const auto waiting = evaluateYield(population, directive, observation, settings, work);
    directive.waitingPoint = Vec3{2.5, 0, 0};
    const auto tooClose = evaluateYield(population, directive, observation, settings, work);
    require(
        approach.preference && approach.preference->action == YieldAction::approach
            && approach.preference->steering
            && approach.preference->steering->target.position == Vec3{1, 0, 0} && refuge.preference
            && refuge.preference->action == YieldAction::giveWay && refuge.preference->steering
            && refuge.preference->steering->target.position == Vec3{0, 0, 1} && waiting.preference
            && waiting.preference->action == YieldAction::hold && waiting.preference->steering
            && waiting.preference->steering->terminalSpeedLimit == 0
            && tooClose.status == NeighborStatus::invalidInput && !tooClose.preference
            && work.used() == 4,
        "select an approach, a refuge or a hold and require space for the stopped body");
}

void yieldClearance() {
    NeighborhoodFixture f;
    const auto self = f.actor(1, {});
    const std::array close{self, f.actor(3, {2.5, 0, 0})};
    const std::array far{self, f.actor(2, {6, 0, 0})};
    const auto blocked = f.make(close), clear = f.make(far), narrow = f.make(far, {1, 1, 1});
    const YieldObservation observed{self.observation, 0, {142, 1}, {f.frame, 2}};
    const YieldSettings settings{.125, .5};
    YieldDirective directive{observed.interaction,
                             {},
                             {1},
                             {2},
                             *Aabb::fromCorners({-.25, -.25, -.25}, {.25, .25, .25}),
                             YieldMode::untilClear,
                             false,
                             {}};
    const auto attempt = [&](const AvoidancePopulation& population, WorkBudget& work) {
        directive.population = population.source()->description().revision;
        return evaluateYield(population, directive, observed, settings, work);
    };
    const auto claimed = attempt(clear, f.work);
    directive.released = true;
    const auto stillBlocked = attempt(blocked, f.work);
    const auto resume = attempt(clear, f.work);
    const auto unobserved = attempt(narrow, f.work);
    WorkBudget insufficient(1);
    const auto exhausted = attempt(clear, insufficient);
    auto displaced = self.observation;
    displaced.state.position.x = .25;
    const auto stale = evaluateYield(
        clear, directive, {displaced, 0, observed.interaction, observed.epoch}, settings, f.work);
    require(claimed.preference && claimed.preference->action == YieldAction::hold
                && stillBlocked.preference && stillBlocked.preference->action == YieldAction::hold
                && stillBlocked.preference->possibleBlockers == 1 && resume.preference
                && resume.preference->action == YieldAction::resume && !resume.preference->steering
                && unobserved.status == NeighborStatus::missingCoverage && !unobserved.preference
                && exhausted.status == NeighborStatus::workLimit && !exhausted.preference
                && stale.status == NeighborStatus::stale && !stale.preference,
            "resume requires release, complete coverage, no possible blocker and exact self");
}
void sidePreferences() {
    Fixture f;
    const SideGuideEpoch expected{f.epoch, {145, 1}};
    const SteeringFrameObservation frame{{}, {1, 0, 0}, {0, 1, 0}, {}, {}, f.epoch, expected.guide};
    const SideGuide guide{frame, -2, 2};
    const MovementObservation body{{1}, {146, 1}, 1, f.epoch.time, f.observed, {}};
    const PassingSample sample{body,
                               *Aabb::fromCorners({-.2, -.2, -.3}, {.2, .2, .2}),
                               *Aabb::fromCorners({1, -.3, -.4}, {2, .3, .7}),
                               f.epoch};
    WorkBudget work(5);
    const auto left =
        resolvePassingSide(guide, expected, SteeringSide::left, body, sample, {.5, .1}, work);
    const auto right =
        resolvePassingSide(guide, expected, SteeringSide::right, body, sample, {.5, .1}, work);
    const auto keep = resolveKeepSide(guide, expected, SteeringSide::right, .5, work);
    require(left.normal && right.normal && keep.normal && work.used() == 5
                && left.normal->target.normal == Vec3{0, 0, -1}
                && left.normal->target.signedDistance >= .7
                && left.normal->target.signedDistance < .7 + 1e-12
                && right.normal->target.signedDistance <= -1.1
                && right.normal->target.signedDistance > -1.1 - 1e-12
                && keep.normal->target.signedDistance == -.5,
            "both passing offsets use the respective faces, with constant work");
    f.settings.plane = SteeringPlaneSettings{1};
    SteeringComposition intent{};
    intent.drive = SteeringDriveRequest{
        steeringAlgorithms::moveVelocity, SteeringVelocityTarget{{.5, .25, .9}}, f.epoch};
    intent.normal = keep.normal;
    WorkBudget steering(64);
    const auto evaluated =
        f.registry.compose(intent, body.state, .5, f.settings, steering, f.memory, f.epoch);
    require(evaluated.velocity && near(*evaluated.velocity, {.5, .25, .5}),
            "lateral correction preserves the forward and vertical components");
}

void sideValidity() {
    Fixture f;
    SideGuideEpoch expected{f.epoch, {145, 1}};
    SteeringFrameObservation frame{{}, {1, 0, 0}, {0, 1, 0}, {}, {}, f.epoch, expected.guide};
    const SideGuide narrow{frame, -.5, .5}, wide{frame, -2, 2};
    MovementObservation body{{1}, {146, 1}, 1, f.epoch.time, f.observed, {}};
    const auto prior = body;
    const PassingSample sample{prior,
                               *Aabb::fromCorners({-.2, -.2, -.2}, {.2, .2, .2}),
                               *Aabb::fromCorners({1, -.3, -.3}, {2, .3, .3}),
                               f.epoch};
    WorkBudget work(32), limited(1);
    const auto unavailable =
        resolvePassingSide(narrow, expected, SteeringSide::left, body, sample, {.25, .25}, work);
    const auto shortWork =
        resolvePassingSide(wide, expected, SteeringSide::left, body, sample, {.25, .25}, limited);
    ++body.version;
    const auto staleBody =
        resolvePassingSide(wide, expected, SteeringSide::left, body, sample, {.25, .25}, work);
    ++expected.guide.revision;
    const auto staleGuide = resolveKeepSide(wide, expected, SteeringSide::left, .5, work);
    frame.revision = expected.guide;
    frame.forward = {-1, 0, 0};
    const auto reversed = resolveKeepSide(wide, expected, SteeringSide::left, .5, work);
    frame.upHint = frame.forward;
    const auto degenerate = resolveKeepSide(wide, expected, SteeringSide::left, .5, work);
    require(unavailable.status == SteeringStatus::incompatibleAxis && !unavailable.normal
                && shortWork.status == SteeringStatus::workLimit && !shortWork.normal
                && staleBody.status == SteeringStatus::staleTarget && !staleBody.normal
                && staleGuide.status == SteeringStatus::staleTarget && !staleGuide.normal
                && reversed.normal && reversed.normal->target.normal == Vec3{0, 0, 1}
                && reversed.normal->target.signedDistance == .5
                && degenerate.status == SteeringStatus::invalidInput && !degenerate.normal,
            "reversal follows the guide and failures leave the requested side unassigned");
}

void laneGuidance() {
    Fixture f;
    const SteeringGuideEpoch expected{f.epoch, {148, 1}};
    const SteeringFrameObservation frame{
        {10, 0, 0}, {1, .25, 0}, {0, 1, 0}, {}, {}, f.epoch, expected.guide};
    const SteeringLaneSection lane{{frame, -1, 1}, 4};
    const auto forward = *frame.forward.unit();
    f.observed.position = frame.origin + forward * .5 + Vec3{0, 0, .5};
    f.settings.plane = SteeringPlaneSettings{1};
    WorkBudget work(3);
    const auto following = followSteeringLane(lane, expected, f.observed.position, 1, work);
    const auto centering = centerSteeringLane(lane, expected, f.observed.position, 1, work);
    const auto stopping = followSteeringLane(lane, expected, {13.75, 0, .5}, 4, work);
    require(following.preference && !following.preference->normal && centering.preference
                && centering.preference->normal
                && near(following.preference->target.position, f.observed.position + forward)
                && centering.preference->target.position == following.preference->target.position
                && stopping.preference
                && near(stopping.preference->target.position,
                        Vec3{13.75, 0, .5} + forward * (4 - 3.75 * forward.x))
                && work.used() == 3,
            "lane aim preserves the offset, caps progress at the end and can add a center plane");
    WorkBudget steering(64);
    const auto along = f.registry.compose(following.preference->composition(),
                                          f.observed,
                                          .5,
                                          f.settings,
                                          steering,
                                          f.memory,
                                          f.epoch);
    const auto corrected = f.registry.compose(centering.preference->composition(),
                                              f.observed,
                                              .5,
                                              f.settings,
                                              steering,
                                              f.memory,
                                              f.epoch);
    require(along.velocity && corrected.velocity && along.velocity->x > 0 && along.velocity->y > 0
                && along.velocity->z == 0 && corrected.velocity->z < 0,
            "centering adds cross-track correction while following an inclined guide");
    const SteeringEpoch later{f.epoch.frame, f.epoch.time + 1};
    status(f.registry.compose(following.preference->composition(),
                              f.observed,
                              .5,
                              f.settings,
                              steering,
                              f.memory,
                              later),
           SteeringStatus::staleTarget);
}

void sectionContracts() {
    Fixture f;
    const SteeringGuideEpoch expected{f.epoch, {148, 1}};
    const auto bounds = *Aabb::fromCorners({-1, -1, -1}, {4, 3, 2});
    SteeringCorridorSection section{bounds, {2, 2, 1}, f.epoch, expected.guide};
    WorkBudget work(8), empty(0);
    const auto selected = followSteeringCorridor(section, expected, {}, 1.5, work);
    const auto atTarget = followSteeringCorridor(section, expected, section.target, 1, work);
    const auto outside = followSteeringCorridor(section, expected, {5, 0, 0}, 1, work);
    const auto limited = followSteeringCorridor(section, expected, {}, 1, empty);
    ++section.revision.revision;
    const auto stale = followSteeringCorridor(section, expected, {}, 1, work);
    section.epoch.frame = {900, 1};
    const auto incompatible = followSteeringCorridor(section, expected, {}, 1, work);
    SteeringFrameObservation frame{{}, {1, 0, 0}, {0, 1, 0}, {}, {}, f.epoch, expected.guide};
    const SteeringLaneSection lane{{frame, .25, .75}, 2};
    const auto missingCenter = centerSteeringLane(lane, expected, {0, 0, -.5}, 1, work);
    const auto invalidDistance = followSteeringLane(lane, expected, {0, 0, -.5}, 0, work);
    require(
        selected.preference && selected.preference->target.position == Vec3{1, 1, .5}
            && !selected.preference->normal && atTarget.preference
            && atTarget.preference->target.position == section.target
            && outside.status == SteeringStatus::incompatibleAxis && !outside.preference
            && limited.status == SteeringStatus::workLimit && !limited.preference
            && stale.status == SteeringStatus::staleTarget && !stale.preference
            && incompatible.status == SteeringStatus::incompatibleFrame && !incompatible.preference
            && missingCenter.status == SteeringStatus::incompatibleAxis && !missingCenter.preference
            && invalidDistance.status == SteeringStatus::invalidSettings
            && !invalidDistance.preference && work.used() == 7,
        "one credit resolves a section or refuses incoherent geometry, dates or limits");
    section.epoch = f.epoch;
    section.revision = expected.guide;
    section.target = {5, 1, 1};
    const auto badTarget = followSteeringCorridor(section, expected, {}, 1, work);
    require(badTarget.status == SteeringStatus::incompatibleAxis && !badTarget.preference,
            "the host target must also be inside the section");
}

void overtakingStages() {
    NeighborhoodFixture f;
    const SteeringGuideEpoch epoch{{f.frame, 2}, {151, 1}};
    const SteeringFrameObservation frame{
        {}, {1, 0, 0}, {0, 1, 0}, {}, {}, epoch.steering, epoch.guide};
    const SideGuide guide{frame, -1.5, 1.5};
    const OvertakeSettings settings{1.25, .25, .25, {.75, .125}};
    std::array actors{f.actor(1, {}), f.actor(2, {1, 0, 0}, {.25, 0, 0})};
    const auto evaluate = [&](WorkBudget& work) {
        const auto population = f.make(actors);
        const TrafficObservation observed{
            actors.front().observation, 0, population.source()->description().revision, epoch};
        return evaluateOvertake(population, guide, observed, 1, SteeringSide::left, settings, work);
    };
    WorkBudget work(14), limited(3);
    const auto shifting = evaluate(work);
    const auto refusedQuota = evaluate(limited);
    actors.front() = f.actor(1, {.25, 0, -.75});
    const auto passing = evaluate(work);
    // The reference point has passed, but the rear of the body has not.
    actors.front() = f.actor(1, {1.125, 0, -.75});
    const auto stillPassing = evaluate(work);
    actors.front() = f.actor(1, {1.625, 0, -.75});
    const auto returning = evaluate(work);
    require(
        shifting.preference && shifting.preference->stage == TrafficStage::shiftToPass
            && std::get<SteeringVelocityTarget>(shifting.preference->drive.target).velocity.x == .25
            && refusedQuota.status == SteeringStatus::workLimit && !refusedQuota.preference
            && passing.preference && passing.preference->stage == TrafficStage::pass
            && std::get<SteeringVelocityTarget>(passing.preference->drive.target).velocity.x == 1.25
            && stillPassing.preference && stillPassing.preference->stage == TrafficStage::pass
            && returning.preference && returning.preference->stage == TrafficStage::returnToLane
            && returning.preference->normal
            && returning.preference->normal->target.signedDistance == 0 && work.used() == 14,
        "side separation and then full longitudinal clearance release the next steering stage");
    actors.back().observation.state.velocity.x = 1.125;
    WorkBudget other(4);
    const auto noAdvantage = evaluate(other);
    require(noAdvantage.status == SteeringStatus::ready && !noAdvantage.preference,
            "a marginal speed difference does not propose a maneuver");
}

void mergeOpenings() {
    NeighborhoodFixture f;
    const SteeringGuideEpoch epoch{{f.frame, 2}, {151, 1}};
    const SteeringFrameObservation frame{
        {}, {1, 0, 0}, {0, 1, 0}, {}, {}, epoch.steering, epoch.guide};
    const SideGuide guide{frame, -1.5, 1.5};
    const MergeSettings settings{1, 1.5, .125, 1};
    std::array actors{f.actor(1, {0, 0, .5}, {.25, 0, 0}),
                      f.actor(2, {2, 0, 0}, {.5, 0, 0}),
                      f.actor(3, {-2, 0, 0}, {1, 0, 0})};
    WorkBudget work(32), shortWork(2);
    const auto evaluate = [&](WorkBudget& credits, bool stale = false) {
        const auto population = f.make(actors);
        auto revision = population.source()->description().revision;
        if (stale)
            ++revision.revision;
        return evaluateMerge(population,
                             guide,
                             {actors.front().observation, 0, revision, epoch},
                             {1, 2},
                             settings,
                             credits);
    };
    const auto matching = evaluate(work);
    const auto shortOpening = evaluate(shortWork);
    const auto stale = evaluate(work, true);
    actors.front().observation.state.velocity.x = .75;
    const auto joining = evaluate(work);
    actors.back() = f.actor(3, {-1.375, 0, 0}, {1.75, 0, 0});
    actors[1] = f.actor(2, {1.375, 0, 0}, {.125, 0, 0});
    const auto closing = evaluate(work);
    actors.back() = f.actor(3, {-.75, 0, 0}, {.125, 0, 0});
    const auto tight = evaluate(work);
    actors.back().knowledge = NeighborKnowledge::positionOnly;
    const auto unknown = evaluate(work);
    require(
        matching.preference && matching.preference->stage == TrafficStage::matchFlow
            && !matching.preference->normal
            && std::get<SteeringVelocityTarget>(matching.preference->drive.target).velocity.x == .75
            && joining.preference && joining.preference->stage == TrafficStage::joinFlow
            && joining.preference->normal && shortOpening.status == SteeringStatus::workLimit
            && !shortOpening.preference && stale.status == SteeringStatus::staleTarget
            && !stale.preference && closing.status == SteeringStatus::ready && !closing.preference
            && tight.status == SteeringStatus::ready && !tight.preference
            && unknown.status == SteeringStatus::missingTargetMotion && !unknown.preference,
        "merge checks both neighbors, matches their speed, and refuses stale or closing openings");
}
} // namespace

namespace {
void fieldSamples() {
    Fixture f;
    f.observed.support = MovementSupport{2};
    const MovementObservation body{{1}, {156, 1}, 1, f.epoch.time, f.observed, {}};
    const SteeringFieldObservation current{body, {f.epoch, {155, 1}}};
    const SteeringVectorSample vector{current, Vec3{1, 1, 2}};
    const SteeringSurfaceSample slope{current, {2}, {0, 1, 1}};
    WorkBudget work(24), limited(1);
    const auto spatial = followVectorField(vector, current, work);
    const auto tangent = followSurfaceFlow(vector, slope, current, work);
    const auto zero = followVectorField({current, Vec3{}}, current, work);
    const auto absent = followVectorField({current, {}}, current, work);
    const auto wrongSupport =
        followSurfaceFlow(vector, {current, {3}, slope.normal}, current, work);
    const auto exhausted = followSurfaceFlow(vector, slope, current, limited);
    auto moved = body;
    ++moved.version;
    const auto stale = followVectorField(vector, {moved, current.epoch}, work);
    const auto otherFrame =
        followVectorField(vector, {body, {{{99, 1}, body.time}, current.epoch.guide}}, work);
    require(
        spatial.drive
            && std::get<SteeringVelocityTarget>(spatial.drive->target).velocity == *vector.velocity
            && tangent.drive
            && near(std::get<SteeringVelocityTarget>(tangent.drive->target).velocity, {1, -.5, .5})
            && zero.drive && std::get<SteeringVelocityTarget>(zero.drive->target).velocity == Vec3{}
            && absent.status == SteeringStatus::missingFieldSample && !absent.drive
            && wrongSupport.status == SteeringStatus::incompatibleAxis && !wrongSupport.drive
            && exhausted.status == SteeringStatus::workLimit && !exhausted.drive
            && stale.status == SteeringStatus::staleTarget && !stale.drive
            && otherFrame.status == SteeringStatus::incompatibleFrame && !otherFrame.drive,
        "a field separates zero, missing coverage, support and dated samples");
}
}
namespace {
void surfaceGuidance() {
    Fixture f;
    f.observed.position = {0, 1, 0};
    const MovementObservation body{{1}, {158, 1}, 1, f.epoch.time, f.observed, {}};
    const SteeringFieldObservation current{body, {f.epoch, {157, 1}}};
    const SteeringSurfaceReference slope{current, SteeringSurfacePlane{{}, {-1, 1, 0}}};
    WorkBudget work(8), empty(0);
    const auto surface = followSurface(slope, current, -.25, work);
    const auto terrain = followTerrain(slope, current, {{0, 2, 0}, 1, .5}, work);
    const auto absent = followSurface({current, {}}, current, 0, work);
    const auto reversed = followTerrain(slope, current, {{0, -1, 0}, 1, .5}, work);
    const auto verticalWall = followTerrain(
        {current, SteeringSurfacePlane{{}, {1, 0, 0}}}, current, {{0, 1, 0}, 1, .5}, work);
    const auto limited = followSurface(slope, current, 0, empty);
    auto newer = current;
    ++newer.epoch.guide.revision;
    const auto stale = followTerrain(slope, newer, {{0, 1, 0}, 1, .5}, work);
    require(surface.normal && surface.normal->target.signedDistance == -.25 && terrain.normal
                && std::abs(terrain.normal->target.signedDistance - std::sqrt(.5)) < 1e-14
                && absent.status == SteeringStatus::missingFieldSample && !absent.normal
                && reversed.status == SteeringStatus::incompatibleAxis && !reversed.normal
                && verticalWall.status == SteeringStatus::incompatibleAxis && !verticalWall.normal
                && limited.status == SteeringStatus::workLimit && !limited.normal
                && stale.status == SteeringStatus::staleTarget && !stale.normal && work.used() == 6,
            "signed surface distance and axial terrain clearance are distinct and dated");
    f.settings.plane = SteeringPlaneSettings{1};
    SteeringComposition intent{};
    intent.normal = terrain.normal;
    intent.drive = SteeringDriveRequest{
        steeringAlgorithms::moveVelocity, SteeringVelocityTarget{{.5, 0, 0}}, f.epoch};
    WorkBudget regulation(32);
    const auto steered =
        f.registry.compose(intent, f.observed, .5, f.settings, regulation, f.memory, f.epoch);
    require(steered.velocity && near(*steered.velocity, {.25, .25, 0}),
            "travel preserves clearance along the elevation axis on the slope");
}
void climbingSupport() {
    Fixture f;
    f.observed.support = MovementSupport{8};
    const MovementObservation body{{1}, {158, 1}, 1, f.epoch.time, f.observed, {}};
    const SteeringFieldObservation current{body, {f.epoch, {157, 1}}};
    const SourceRevision model{159, 1};
    const SteeringVectorSample vector{current, Vec3{.25, .75, -.125}};
    const SteeringSurfaceSample surface{current, {8}, {2, 0, 0}};
    WorkBudget work(24), limited(2);
    const auto climbing = climbDirection(vector, {surface, model}, current, model, work);
    const auto forbidden = climbDirection(vector, {surface, {}}, current, model, work);
    const auto otherModel = climbDirection(vector, {surface, model}, current, {159, 2}, work);
    const auto noSample = climbDirection({current, {}}, {surface, model}, current, model, work);
    const auto exhausted = climbDirection(vector, {surface, model}, current, model, limited);
    auto detached = body;
    detached.state.support.reset();
    const SteeringFieldObservation airborne{detached, current.epoch};
    const auto noSupport = climbDirection(
        {airborne, vector.velocity}, {{airborne, {8}, {2, 0, 0}}, model}, airborne, model, work);
    require(climbing.drive
                && std::get<SteeringVelocityTarget>(climbing.drive->target).velocity
                       == Vec3{0, .75, -.125}
                && forbidden.status == SteeringStatus::incompatibleAxis && !forbidden.drive
                && otherModel.status == SteeringStatus::staleTarget && !otherModel.drive
                && noSample.status == SteeringStatus::missingFieldSample && !noSample.drive
                && exhausted.status == SteeringStatus::workLimit && !exhausted.drive
                && noSupport.status == SteeringStatus::incompatibleAxis && !noSupport.drive,
            "climbing requires exact support, coverage and host permission for the selected model");
}
}
int main(int argc, char** argv) {
    try {
        require(argc == 2, "one target category");
        const std::string_view name = argv[1];
        if (name == "configuration")
            configuration();
        else if (name == "geometry")
            geometry();
        else if (name == "composition")
            composition();
        else if (name == "validity")
            validity();
        else if (name == "resources")
            resources();
        else if (name == "offset-frame")
            offsetFrame();
        else if (name == "offset-validity")
            offsetValidity();
        else if (name == "region-selection")
            regionSelection();
        else if (name == "trail-geometry")
            trailGeometry();
        else if (name == "trail-contracts")
            trailContracts();
        else if (name == "region-contracts")
            regionContracts();
        else if (name == "wander-sampling")
            wanderSampling();
        else if (name == "random-point-sampling")
            randomPointSampling();
        else if (name == "flock-preferences")
            flockPreferences();
        else if (name == "flock-limits")
            flockLimits();
        else if (name == "formation-center")
            formationCenter();
        else if (name == "formation-slots")
            formationSlots();
        else if (name == "formation-revisions") {
            formationRevisions();
            freeFormationSlots();
        } else if (name == "queue-order")
            queueOrder();
        else if (name == "queue-braking")
            queueBraking();
        else if (name == "yield-decisions")
            yieldDecisions();
        else if (name == "yield-clearance")
            yieldClearance();
        else if (name == "side-preferences")
            sidePreferences();
        else if (name == "side-validity")
            sideValidity();
        else if (name == "lane-guidance")
            laneGuidance();
        else if (name == "section-contracts")
            sectionContracts();
        else if (name == "overtaking-stages")
            overtakingStages();
        else if (name == "merge-openings")
            mergeOpenings();
        else if (name == "field-samples")
            fieldSamples();
        else if (name == "surface-guidance")
            surfaceGuidance();
        else if (name == "climbing-support")
            climbingSupport();
        else
            return 2;
        std::printf("steering target %s passed\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "steering target: %s\n", error.what());
        return 1;
    }
}
