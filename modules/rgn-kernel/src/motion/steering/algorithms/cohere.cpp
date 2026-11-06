// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../detail/flock_sample.h"

namespace rgn::steering_detail {
std::optional<Vec3> cohere(const FlockSample& sample, const FlockSettings& settings) noexcept {
    const auto& influence = settings.cohesion;
    if (influence.weight == 0 || sample.distance > influence.radius)
        return {};
    return (sample.displacement / influence.radius) * settings.cohesionSpeed;
}
} // namespace rgn::steering_detail
