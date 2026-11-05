// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "attempt.h"

namespace rgn {
MovementSampling sampleMovement(const MovementModel& model,
                                const MovementCandidate& candidate,
                                double elapsed,
                                MovementWorld& world,
                                std::size_t scratchBytes,
                                WorkBudget& work,
                                std::pmr::memory_resource& upstream) {
    const auto before = work.used();
    detail::QuotaResource quota(scratchBytes, upstream);
    std::pmr::monotonic_buffer_resource scratch(&quota);
    WorkContext context{work, scratch};
    movement_detail::Attempt attempt(
        model, world, context, quota, candidate.sourceRevision(), candidate.modelRevision());
    movement_detail::Trajectory trajectory(attempt, candidate);
    const auto result = trajectory.sample(elapsed);
    return {result.status, result.sample, {work.used() - before, quota.peak()}};
}
} // namespace rgn
