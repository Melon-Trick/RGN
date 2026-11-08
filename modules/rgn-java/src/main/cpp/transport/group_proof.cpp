// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "group_proof.h"
#include "avoidance_snapshot.h"

namespace rgn_java {
RgnStatus buildGroupPopulation(const RgnGroupStartInput& input,
                               std::span<const RgnGroupStartActor> actors,
                               const rgn::Aabb& coverage,
                               rgn::WorkContext& context,
                               std::optional<rgn::AvoidancePopulation>& output) {
    // The group proof uses continuous separation alone. Its population still
    // needs a canonical nonzero axis and nonnegative solver coefficients.
    return buildPopulation({revision(input.world),
                            {revision(input.population),
                             revision(input.frame),
                             input.sampledAt,
                             input.validUntil,
                             coverage},
                            {input.maximumActors, input.maximumLeafActors, input.maximumBytes},
                            {input.horizon,
                             input.maximumActorSpeed,
                             input.maximumActorRadius,
                             input.clearance,
                             {1, 0, 0},
                             0,
                             0,
                             0}},
                           actors,
                           context,
                           output);
}
} // namespace rgn_java
