// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "velocity_projection.h"

namespace rgn::avoidance_detail {
enum class OrcaResponsibility {
    reciprocal,
    full
};
struct OrcaPair {
    // B minus A, in a common frame and at the same instant. This private
    // construction treats supplied binary64 coefficients as exact. An owner
    // must establish synchronized observations, hulls and prediction separately.
    Vec3 displacement, selfVelocity, otherVelocity;
    double combinedRadius, horizon;
    // Shared, nonzero axis used to choose a lateral direction for a tie.
    Vec3 sideAxis;
    double perpendicularTolerance; // speed units, used only for a direction tie
    double normalInset;            // dimensionless, into the polar cone
    double maximumViolation;       // reserve the D55 coefficient-space allowance
    OrcaResponsibility responsibility;
    // Bound on other-center displacement away from otherVelocity*t, divided
    // by t. Only full responsibility supports nonzero uncertainty.
    double otherSpeedUncertainty{};
};
enum class OrcaConstraintStatus {
    ready,
    invalidInput,
    workLimit,
    notSeparated,
    numericRange
};
struct OrcaConstraint {
    OrcaConstraintStatus status;
    std::optional<VelocityPlane> plane;
    std::uint64_t work{};
};
// Kinematic constraint construction for positive spherical radii/horizon.
// Full responsibility bounds B within otherSpeedUncertainty*t of its nominal
// linear position at every t in the horizon. Reciprocal use
// requires the opposite plane from the same pair data, policy and arithmetic,
// with simultaneous adoption. Never infer this from execution ownership.
// No allocations, retained state, fallbacks, partial plane or physical effect.
// Same interval arithmetic requirements as D55. This is NOT movement admission.
OrcaConstraint makeOrcaConstraint(const OrcaPair&, WorkBudget&) noexcept;
} // namespace rgn::avoidance_detail
