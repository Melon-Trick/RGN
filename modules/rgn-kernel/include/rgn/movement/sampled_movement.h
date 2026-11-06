// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement_builder.h>

namespace rgn {
struct SampledMovementStep {
    MovementState terminal;
    // Host-declared enclosure of the whole reference sweep during this tick.
    Aabb sweep;
};
struct SampledMovementInput {
    SourceRevision source, model;
    MovementBody body;
    MovementState initial;
    std::span<const SampledMovementStep> steps;
    MovementContact contact;
    double cost;
    int priority;
};

// One owned, immutable trace in host ticks. A successful model accepts exactly
// this body, revision, duration and full endpoints. Advances and samples
// use integer tick boundaries. An asynchronous host can apply several ticks
// in one command and must check intermediate effects before reporting success.
// Sampled velocities are
// host states, and the acceleration channel is unused. Fractional bounds
// conservatively include every touched tick. Host validation still certifies
// the entire body, action feasibility and contact, including within each tick.
// The byte cap covers model/control block and trace storage. The fixed quota
// owner is separately allocated upstream, which must outlive all references.
[[nodiscard]] MovementCreation makeSampledMovement(const SampledMovementInput&,
                                                   std::size_t maximumBytes,
                                                   WorkBudget&,
                                                   std::pmr::memory_resource&) noexcept;
} // namespace rgn
