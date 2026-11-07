// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "yaw_phase.h"
#include <algorithm>
#include <bit>
#include <cmath>

namespace rgn::studio::simulation {
using namespace interval_detail;

YawPhaseBuild YawPhase::build(const MovementRequest& request,
                              const YawActuatorSettings& settings) noexcept {
    if (!std::isfinite(settings.maximumSpeed) || settings.maximumSpeed < 0
        || !std::isfinite(settings.maximumAcceleration) || settings.maximumAcceleration < 0)
        return {MovementStatus::invalidSettings};
    const auto initial = std::bit_cast<double>(request.initial.hostState);
    const auto terminal = std::bit_cast<double>(request.terminal.hostState);
    const auto duration = request.duration;
    if (!std::isfinite(duration) || duration <= 0)
        return {MovementStatus::invalidInput, MovementRefusal::duration};
    const auto [minimum, maximum] = std::minmax(initial, terminal);
    if (!std::isfinite(initial) || !std::isfinite(terminal)
        || !YawRange::fromCayley(minimum, maximum, settings.chart))
        return {MovementStatus::invalidInput, MovementRefusal::capability};
    if (initial != terminal) {
        // p uses 3u²-2u³. |yaw'| <= 2|p'| and
        // |yaw''| <= 2|p''|+4|p'|² for |p|<=1. Enclose the
        // extrema before testing the limits. O(1), no retained samples.
        const auto span = add({maximum, maximum}, {-minimum, -minimum});
        const Interval inverse{down(1 / duration), up(1 / duration)};
        const auto rate = mul(span, inverse);
        const auto speed = mul({1.5, 1.5}, rate);
        const auto angularSpeed = mul({2, 2}, speed);
        const auto acceleration = mul({6, 6}, mul(rate, inverse));
        const auto angularAcceleration =
            add(mul({2, 2}, acceleration), mul({4, 4}, mul(speed, speed)));
        if (!angularSpeed.valid() || !angularAcceleration.valid())
            return {MovementStatus::numericRange};
        if (angularSpeed.hi > settings.maximumSpeed)
            return {MovementStatus::refused, MovementRefusal::velocity};
        if (angularAcceleration.hi > settings.maximumAcceleration)
            return {MovementStatus::refused, MovementRefusal::acceleration};
    }
    return {MovementStatus::ready,
            MovementRefusal::none,
            YawPhase(initial, terminal, duration, settings.chart)};
}

double YawPhase::parameter(double time) const noexcept {
    if (time <= 0)
        return initial_;
    if (time >= duration_)
        return terminal_;
    const auto u = time / duration_;
    const auto progress = u * u * std::fma(-2, u, 3);
    const auto [minimum, maximum] = std::minmax(initial_, terminal_);
    return std::clamp(std::fma(terminal_ - initial_, progress, initial_), minimum, maximum);
}

std::uint64_t YawPhase::stateAt(double time) const noexcept {
    return std::bit_cast<std::uint64_t>(parameter(time));
}

std::optional<YawRange> YawPhase::yawRange(double begin, double end) const noexcept {
    if (!(begin >= 0 && begin <= end && end <= duration_))
        return {};
    if (begin == end || initial_ == terminal_) {
        const auto pose = parameter(begin);
        return YawRange::fromCayley(pose, pose, chart_);
    }
    // Enclose the actual binary64 evaluation, with the same endpoint
    // clipping as the actuator. O(1) per interval and no scratch allocation.
    const Interval u{std::max(0., down(begin / duration_)), std::min(1., up(end / duration_))};
    const auto progress = mul(mul(u, u), add({3, 3}, mul({-2, -2}, u)));
    const auto delta = terminal_ - initial_;
    const auto value = add({initial_, initial_}, mul({delta, delta}, progress));
    if (!value.valid())
        return {};
    const auto [minimum, maximum] = std::minmax(initial_, terminal_);
    const auto first = parameter(begin), last = parameter(end);
    return YawRange::fromCayley(std::clamp(std::min({value.lo, first, last}), minimum, maximum),
                                std::clamp(std::max({value.hi, first, last}), minimum, maximum),
                                chart_);
}
}
