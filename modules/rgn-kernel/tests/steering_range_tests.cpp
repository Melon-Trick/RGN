// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/navigation.h>
#include "support/tracking_resource.h"
#include <algorithm>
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
bool near(Vec3 first, Vec3 second) {
    return (first - second).length() < 1e-11;
}
void status(const SteeringEvaluation& value, SteeringStatus expected) {
    require(value.status == expected && bool(value.velocity) == (expected == SteeringStatus::ready),
            "typed status without partial preference");
}
struct Fixture {
    SteeringRegistry registry;
    rgn_tests::TrackingResource memory;
    MovementState body{{}, {}, {}, 0};
    SteeringSettings settings{100, 1000, 0, 1, 8, 8192, {}, {}, SteeringRangeSettings{1, 2, 3, 2}};
    SteeringEpoch epoch{{1, 1}, 1};
    SteeringTargetMotion motion{{1, 0, 0}, {1, 1}, {2, 1}, 0, 2};
    std::array<SteeringTerm, 1> terms{{{steeringAlgorithms::maintainRange, {4, 0, 0}, 1}}};
    WorkBudget work{100000};
    SteeringEvaluation evaluate(double interval = .5) {
        return registry.evaluate(terms, body, interval, settings, work, memory, epoch);
    }
};
NavigationSettings navigation(const SteeringSettings& settings) {
    return {std::string(searchAlgorithms::aStar),
            {64, 64, 65536},
            {65536, 1e-7, 1e-7},
            {4, 65536, 65536},
            {1e-6, 1e-6, 1e-6, .125, 65536},
            65536,
            {},
            settings};
}
void geometry() {
    Fixture f;
    require(near(*f.evaluate().velocity, {1, 0, 0}), "outside range moves inward");
    f.terms[0].target = {1, 0, 0};
    require(near(*f.evaluate().velocity, {-.5, 0, 0}), "inside range moves outward");
    f.terms[0].target = {2, 0, 0};
    require(*f.evaluate().velocity == Vec3{}, "preferred distance has zero static correction");
    f.terms[0].target = {3, 4, 0};
    require(near(*f.evaluate().velocity, {.9, 1.2, 0}), "radial correction in arbitrary plane");
    f.terms[0].target = {0, 0, -4};
    require(near(*f.evaluate().velocity, {0, 0, -1}), "same kernel in spatial direction");
    f.terms[0].target = {4, 0, 0};
    f.terms[0].motion = &f.motion;
    require(near(*f.evaluate().velocity, {2.5, 0, 0}),
            "current target age compensated once, feedforward added without averaging");
    f.terms[0].strategy = steeringAlgorithms::maintainBand;
    f.terms[0].motion = nullptr;
    for (double distance : {1., 2., 3.}) {
        f.terms[0].target = {distance, 0, 0};
        require(*f.evaluate().velocity == Vec3{}, "closed band has no radial correction");
    }
    f.terms[0].target = {.5, 0, 0};
    require(near(*f.evaluate().velocity, {-.25, 0, 0}), "band corrects toward lower edge");
    f.terms[0].target = {4, 0, 0};
    require(near(*f.evaluate().velocity, {.5, 0, 0}), "band corrects toward upper edge");
    f.terms[0].target = {1, 0, 0};
    f.terms[0].motion = &f.motion;
    require(near(*f.evaluate().velocity, {1, 0, 0}),
            "inside moving band still matches target velocity");
    f.terms[0].motion = nullptr;
    f.terms[0].target = {};
    status(f.evaluate(), SteeringStatus::undefinedDirection);
    f.settings.range = SteeringRangeSettings{0, 0, 0, 2};
    require(*f.evaluate().velocity == Vec3{}, "zero range and coincident static point literal");
    f.terms[0].motion = &f.motion;
    f.terms[0].target = {-1, 0, 0};
    require(near(*f.evaluate().velocity, {1, 0, 0}),
            "coincident moving zero range has no invented axis");
}
void dynamics() {
    for (double step : {.125, .5, 1.}) {
        Fixture f;
        f.settings.range = SteeringRangeSettings{0, 0, 0, 2};
        f.motion.velocity = {.5, 0, 0};
        f.terms[0].motion = &f.motion;
        double target = 4, largestResidual{};
        for (unsigned iteration = 0; iteration < 64; ++iteration) {
            const auto time = iteration * step;
            f.epoch.time = time;
            f.motion.sampledAt = time - .125;
            f.motion.validUntil = time + step;
            ++f.motion.observation.revision;
            f.terms[0].target = {target - .5 * .125, 0, 0};
            const auto before = f.body;
            const auto e = target - before.position.x, w = before.velocity.x - .5;
            const auto a = step / f.settings.range->responseTime;
            const auto expectedError = (1 - a / 2) * e - step * w / 2;
            const auto preference = f.evaluate(step);
            status(preference, SteeringStatus::ready);
            // Independent scalar integration of the velocity ramp. This is a
            // mathematical oracle, not a replacement for ForceHost qualification.
            for (unsigned part = 0; part < 8; ++part) {
                const auto start =
                    before.velocity.x + (preference.velocity->x - before.velocity.x) * (part / 8.);
                const auto end = before.velocity.x
                                 + (preference.velocity->x - before.velocity.x) * ((part + 1) / 8.);
                f.body.position.x += (start + end) * .5 * (step / 8);
                target += .5 * (step / 8);
            }
            f.body.velocity = *preference.velocity;
            largestResidual =
                std::max(largestResidual, std::abs(target - f.body.position.x - expectedError));
            require(largestResidual < 1e-11,
                    "actual preference agrees with independently derived ramp recurrence");
        }
        require(std::abs(target - f.body.position.x) < .1 && std::abs(f.body.velocity.x - .5) < .1,
                "finite unconstrained corpus settles relative position and speed");
        std::printf("relative step=%g residual=%.9g final_error=%.9g\n",
                    step,
                    largestResidual,
                    target - f.body.position.x);
    }
    Fixture f;
    status(f.evaluate(4), SteeringStatus::incompatibleInterval);
    status(f.evaluate(std::nextafter(4., 0.)), SteeringStatus::ready);
    status(f.evaluate(std::nextafter(4., 5.)), SteeringStatus::incompatibleInterval);
    {
        Fixture tiny;
        const auto unit = std::numeric_limits<double>::denorm_min();
        tiny.settings.range = SteeringRangeSettings{0, 0, 0, 2 * unit};
        tiny.terms[0].target = {};
        status(tiny.evaluate(3 * unit), SteeringStatus::ready);
        status(tiny.evaluate(4 * unit), SteeringStatus::incompatibleInterval);
        tiny.settings.range->responseTime = std::numeric_limits<double>::max();
        tiny.settings.maximumAcceleration = 0;
        status(tiny.evaluate(std::numeric_limits<double>::max()), SteeringStatus::ready);
    }
    f.settings.range->preferredDistance = f.settings.range->minimumDistance = 0;
    f.settings.maximumSpeed = .5;
    const auto clipped = f.evaluate();
    require(clipped.velocity && clipped.velocity->x == .5,
            "speed saturation remains explicit and does not imply error convergence");
    f.body.velocity = {10, 0, 0};
    f.settings.maximumAcceleration = 1;
    require(f.evaluate().velocity == Vec3{9.5, 0, 0},
            "overspeed braking respects common acceleration precedence");
}
void configuration() {
    Fixture f;
    auto values = navigation(f.settings);
    NavigationOverrides profile, request;
    profile.steering = f.settings;
    profile.steering->range = SteeringRangeSettings{1, 3, 4, 2};
    request.steering = f.settings;
    request.steering->range->responseTime = 4;
    NavigationOverridePolicy allowed{};
    allowed.steering = true;
    auto resolver = NavigationConfigurationBuilder()
                        .common(values, {1, 1})
                        .profile(profile, {2, 1})
                        .requestPolicy(allowed);
    auto first = resolver.resolve({3, 1}, 256);
    auto second = resolver.request(request, {4, 1}).resolve({5, 1}, 256);
    require(first.configuration && second.configuration
                && first.configuration->values().steering->range->preferredDistance == 3
                && first.configuration->values().steering->range->responseTime == 2
                && second.configuration->values().steering->range->responseTime == 4
                && second.configuration->origins().steering == ConfigurationOrigin::request,
            "typed range resolves atomically with provenance and immutable previous snapshot");
    const auto before = f.body;
    auto result = NavigationBuilder()
                      .configuration(*first.configuration)
                      .steer(f.registry, f.terms, f.body, .5, f.work, f.memory);
    require(result.velocity && near(*result.velocity, {.5, 0, 0}) && f.body == before
                && result.configuration == SourceRevision{3, 1},
            "builder composes resolved range without effects");
    request.steering->range.reset();
    auto removed = resolver.request(request, {6, 1}).resolve({7, 1}, 256);
    require(removed.configuration && !removed.configuration->values().steering->range,
            "replacement does not inherit a missing range block");
    require(resolver.requestPolicy({}).resolve({8, 1}, 256).status
                == ConfigurationStatus::forbiddenOverride,
            "no range override without request permission");
    values.steering->range->responseTime = 0;
    require(NavigationConfigurationBuilder()
                    .common(values, {9, 1})
                    .profile(profile, {2, 1})
                    .resolve({10, 1}, 256)
                    .status
                == ConfigurationStatus::invalidSettings,
            "invalid common range cannot be masked by a valid profile");
}
void validity() {
    Fixture f;
    for (const auto& invalid :
         std::array{SteeringRangeSettings{-1, 2, 3, 2},
                    SteeringRangeSettings{2, 1, 3, 2},
                    SteeringRangeSettings{1, 3, 2, 2},
                    SteeringRangeSettings{1, 2, 3, 0},
                    SteeringRangeSettings{1, 2, 3, std::numeric_limits<double>::infinity()}}) {
        f.settings.range = invalid;
        status(f.evaluate(), SteeringStatus::invalidSettings);
    }
    f.settings.range.reset();
    status(f.evaluate(), SteeringStatus::invalidSettings);
    std::array<SteeringTerm, 2> pair{{{steeringAlgorithms::seek, {10, 0, 0}, 1}, f.terms[0]}};
    pair[1].weight = 0;
    status(f.registry.evaluate(pair, f.body, .5, f.settings, f.work, f.memory),
           SteeringStatus::invalidSettings);
    f.settings.range = SteeringRangeSettings{1, 2, 3, 2};
    status(f.registry.evaluate(pair, f.body, 4, f.settings, f.work, f.memory),
           SteeringStatus::incompatibleInterval);
    f.terms[0].motion = &f.motion;
    f.motion.validUntil = .5;
    status(f.evaluate(), SteeringStatus::staleTarget);
    f.motion.validUntil = 2;
    f.motion.frame.revision = 2;
    status(f.evaluate(), SteeringStatus::incompatibleFrame);
    f.terms[0].motion = nullptr;
    f.terms[0].target = {};
    status(f.evaluate(), SteeringStatus::undefinedDirection);
    f.terms[0].target = {std::numeric_limits<double>::max(), 0, 0};
    f.body.position = {-std::numeric_limits<double>::max(), 0, 0};
    status(f.evaluate(), SteeringStatus::numericRange);
    f.body.position = {};
    f.settings.range->responseTime = std::numeric_limits<double>::denorm_min();
    status(f.evaluate(std::numeric_limits<double>::denorm_min()), SteeringStatus::numericRange);
    f.settings.range = SteeringRangeSettings{1, 2, 3, 2};
    f.terms[0].target = {4, 0, 0};
    f.terms[0].motion = &f.motion;
    f.motion.frame.revision = 1;
    f.motion.velocity = {1, 0, 0};
    f.motion.sampledAt = f.epoch.time;
    const auto first = f.evaluate();
    f.motion.velocity = {-1, 0, 0};
    ++f.motion.observation.revision;
    const auto second = f.evaluate();
    require(first.velocity && second.velocity && *first.velocity == Vec3{2, 0, 0}
                && *second.velocity == Vec3{},
            "registry retains no moving target history between agents");
}
void resources() {
    Fixture f;
    const auto result = f.evaluate();
    require(result.velocity && result.statistics.work == 3 && result.statistics.peakBytes == 0
                && f.memory.allocations == 0,
            "range has no per-call heap or retained workspace");
    for (std::uint64_t count = 0; count < result.statistics.work; ++count) {
        WorkBudget limit(count);
        status(f.registry.evaluate(f.terms, f.body, .5, f.settings, limit, f.memory),
               SteeringStatus::workLimit);
        require(limit.used() <= count, "range never renews credits");
    }
    f.memory.refuse = true;
    status(f.evaluate(), SteeringStatus::ready);
    const std::array<SteeringTerm, 2> blend{
        {f.terms[0], {steeringAlgorithms::maintainBand, f.terms[0].target, 3}}};
    const auto blended = f.registry.evaluate(blend, f.body, .5, f.settings, f.work, f.memory);
    require(blended.velocity && near(*blended.velocity, {.625, 0, 0}),
            "range/band share existing weighted composition without a convergence promise");
    double validated{}, calculated{};
    require(f.registry.add(
                "host.interval",
                [&](const auto& input, auto&, auto&) {
                    calculated = input.interval;
                    return SteeringVelocity{SteeringStatus::ready, Vec3{}};
                },
                [&](const auto& input, auto&, auto&) {
                    validated = input.interval;
                    return SteeringStatus::ready;
                }),
            "extension sees actual explicit interval");
    f.terms[0].strategy = "host.interval";
    status(f.evaluate(.375), SteeringStatus::ready);
    require(validated == .375 && calculated == .375,
            "same duration reaches validator and calculation");
    std::printf("range work=%llu peak=%zu allocations=%zu settings_bytes=%zu input_bytes=%zu\n",
                static_cast<unsigned long long>(result.statistics.work),
                result.statistics.peakBytes,
                f.memory.allocations,
                sizeof(SteeringSettings),
                sizeof(SteeringInput));
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc == 2, "one range category");
        const std::string_view category = argv[1];
        if (category == "geometry")
            geometry();
        else if (category == "dynamics")
            dynamics();
        else if (category == "configuration")
            configuration();
        else if (category == "validity")
            validity();
        else if (category == "resources")
            resources();
        else
            return 2;
        std::printf("steering range %s passed\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "steering range: %s\n", error.what());
        return 1;
    }
}
