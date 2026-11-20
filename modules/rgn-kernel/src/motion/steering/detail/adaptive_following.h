// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/world/geometry.h>

namespace rgn::steering_detail {
double adaptiveGuideDistance(double speed,
                             double minimumDistance,
                             double maximumDistance,
                             double lookAheadTime) noexcept;
std::optional<double> cornerPreferredSpeed(Vec3 incoming,
                                           Vec3 outgoing,
                                           double maximumSpeed,
                                           double maximumLateralAcceleration) noexcept;
}
