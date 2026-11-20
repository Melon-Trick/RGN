// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../detail/adaptive_following.h"
#include <algorithm>
#include <cmath>

namespace rgn::steering_detail {
double adaptiveGuideDistance(double speed,
                             double minimumDistance,
                             double maximumDistance,
                             double lookAheadTime) noexcept {
    // O(1) arithmetic, time and scratch, with a finite upper bound even
    // when multiplying a finite speed by the configured horizon overflows.
    return std::clamp(speed * lookAheadTime, minimumDistance, maximumDistance);
}

std::optional<double> cornerPreferredSpeed(Vec3 incoming,
                                           Vec3 outgoing,
                                           double maximumSpeed,
                                           double maximumLateralAcceleration) noexcept {
    const auto inLength = incoming.length();
    const auto outLength = outgoing.length();
    if (!std::isfinite(inLength) || !std::isfinite(outLength))
        return {};
    if (inLength == 0 || outLength == 0)
        return maximumSpeed;

    // O(1) time and scratch for exactly two adjacent chords. The norm of
    // the tangent change is 2*sin(angle/2). Estimate curvature by dividing
    // by the shorter chord. This controls a preference, with no claim about
    // continuous curvature or collision clearance of the prepared phase.
    const auto turn = (outgoing / outLength - incoming / inLength).length();
    if (turn == 0)
        return maximumSpeed;
    const auto speed = std::sqrt(maximumLateralAcceleration)
                       * (std::sqrt(std::min(inLength, outLength)) / std::sqrt(turn));
    return std::min(maximumSpeed, speed);
}
}
