// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../../motion/avoidance/detail/orca_population.h"
#include <vector>

namespace rgn::navigation_detail {
struct AvoidanceFailure {
    MovementStatus status;
    MovementRefusal refusal{MovementRefusal::none};
};
AvoidanceFailure avoidanceFailure(avoidance_detail::OrcaPopulationStatus) noexcept;
bool validPhaseAvoidance(const AvoidancePhaseSettings&) noexcept;

// Borrowed for one admission only. No observation, peer or scratch survives it.
struct PhaseAvoidance {
    const AvoidancePhaseSettings& settings;
    const AvoidancePhaseInput& input;
    const MovementObservation& observation;
    bool requiresHull;

    AvoidanceFailure preflight(double duration, WorkBudget&) const noexcept;
    avoidance_detail::VelocityReach
    reach(double acceleration, double duration, double tolerance) const noexcept;
    // Call after preflight. O(K) indices and planes, with K bounded by the
    // configured limit and snapshot size. Projection reuses these planes.
    avoidance_detail::OrcaConstraints constrain(Vec3 preferred,
                                                double maximumSpeed,
                                                std::pmr::vector<avoidance_detail::VelocityPlane>&,
                                                WorkContext&) const;
    MovementBodyCheck verify(const MovementCandidate&, MovementTrajectory&, WorkContext&) const;

private:
    std::size_t capacity() const noexcept;
    MovementStatus validatePermit(double duration, WorkBudget&) const noexcept;
};
} // namespace rgn::navigation_detail
