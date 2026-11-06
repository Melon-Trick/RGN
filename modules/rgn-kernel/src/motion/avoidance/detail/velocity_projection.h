// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/avoidance.h>
#include <rgn/world/geometry.h>
#include <rgn/support/work_budget.h>
#include <rgn/support/interval_arithmetic.h>
#include <span>
#include <cstddef>

namespace rgn::avoidance_detail {
// Common coefficient-space dot enclosure for construction and verification.
interval_detail::Interval dotBounds(Vec3, Vec3) noexcept;
std::optional<double> upperLength(Vec3) noexcept;
bool validVelocityPlane(const AvoidanceVelocityPlane&) noexcept;
// Nullopt denotes unrepresentable interval arithmetic, false an unproven residual.
std::optional<bool> certifyVelocityPlane(const AvoidanceVelocityPlane&, Vec3) noexcept;
struct VelocityReach {
    Vec3 center;
    double radius, tolerance;
};
std::optional<bool> certifyVelocityReach(const VelocityReach&, Vec3) noexcept;
std::optional<bool> certifyVelocitySpeed(Vec3, double maximumSpeed) noexcept;
// Computed coefficient space: dot(normal, velocity) <= offset. This is NOT
// geometry, cooperation, an ORCA construction or a physical motion certificate.
struct VelocityPlane {
    Vec3 normal;
    double offset;
};
struct VelocityProjection {
    std::span<const VelocityPlane> planes;
    Vec3 preferred;
    double maximumSpeed;
    // Caller-owned numerical allowance, in coefficient/velocity units. The
    // candidate is checked conservatively against offset+allowance and speed
    // maximumSpeed+allowance. A safety composition MUST reserve this allowance;
    // it cannot advertise these relaxed computed planes as physical guarantees.
    // Zero stays literal and may refuse a rounded boundary candidate.
    double maximumViolation;
    std::size_t maximumPlanes;
    std::optional<AvoidanceVelocityPlane> velocityPlane{};
    std::optional<VelocityReach> reach{};
};
enum class ProjectionStatus {
    candidate,
    invalidInput,
    planeLimit,
    workLimit,
    numericRange,
    noCandidate // No exact infeasibility certificate is claimed.
};
struct ProjectionStatistics {
    std::uint64_t work{}, planeTests{}, lineTests{}, planeSolves{}, lineSolves{};
};
struct ProjectedVelocity {
    ProjectionStatus status;
    std::optional<Vec3> velocity;
    ProjectionStatistics statistics;
    // Conservative computed-coefficient bounds, meaningful only for candidate.
    double maximumViolationBound{}, squaredSpeedUpper{};
};
// Deterministic closest-point construction in fixed 3D or on an affine disk,
// optionally restricted to a second ball around the observed velocity.
// Finite intermediates required. Numerical
// feasibility is checked, exact optimality and physical execution are NOT.
// Borrows input only through this call. No callbacks, allocations, retained
// state, retries, partial result or implicit work grant. Shared immutable inputs
// and separate budgets allow concurrent calls. Units/numerical margin belong to
// caller. Same arithmetic prerequisites as the common interval kernels: IEC 559
// doubles, gradual underflow, no fast-math. No rounding/flush mode changes.
ProjectedVelocity projectVelocity(const VelocityProjection&, WorkBudget&) noexcept;
} // namespace rgn::avoidance_detail
