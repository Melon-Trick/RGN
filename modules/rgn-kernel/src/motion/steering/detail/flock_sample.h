// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/flock.h>

namespace rgn::steering_detail {
struct FlockSample {
    const NeighborObservation& neighbor;
    Vec3 displacement;
    double distance;
};
std::optional<Vec3> separate(const FlockSample&, const FlockSettings&) noexcept;
std::optional<Vec3> cohere(const FlockSample&, const FlockSettings&) noexcept;
std::optional<Vec3> align(const FlockSample&, const FlockSettings&) noexcept;
} // namespace rgn::steering_detail
