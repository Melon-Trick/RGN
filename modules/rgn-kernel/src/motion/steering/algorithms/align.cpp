// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../detail/flock_sample.h"

namespace rgn::steering_detail {
std::optional<Vec3> align(const FlockSample& sample, const FlockSettings& settings) noexcept {
    const auto& influence = settings.alignment;
    if (influence.weight == 0 || sample.distance > influence.radius
        || sample.neighbor.knowledge != NeighborKnowledge::linearVelocity)
        return {};
    return sample.neighbor.observation.state.velocity;
}
} // namespace rgn::steering_detail
