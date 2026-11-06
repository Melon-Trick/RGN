// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../detail/flock_sample.h"

namespace rgn::steering_detail {
std::optional<Vec3> separate(const FlockSample& sample, const FlockSettings& settings) noexcept {
    const auto& influence = settings.separation;
    if (influence.weight == 0 || sample.distance >= influence.radius || sample.distance == 0)
        return {};
    const auto magnitude = settings.separationSpeed * (1 - sample.distance / influence.radius);
    return *sample.displacement.unit() * -magnitude;
}
} // namespace rgn::steering_detail
