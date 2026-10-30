#pragma once

#include <rgn/navigation/foundation/navigation_types.h>

#include <cmath>

namespace rgn::test_lab {

// All choices are required from the caller; there is no hidden query-accuracy
// default. Collision tolerance is a world-space distance, penetration tolerance
// a relative fraction. Preferred normal selects a witness, never a support grant.
struct PhysicsTerrainContactQuery {
    Vec3 preferredNormal;
    float collisionTolerance;
    float penetrationTolerance;

    PhysicsTerrainContactQuery(Vec3 preference, float collisionAccuracy, float penetrationAccuracy) noexcept
        : preferredNormal(preference), collisionTolerance(collisionAccuracy),
          penetrationTolerance(penetrationAccuracy) {}

    [[nodiscard]] bool valid() const noexcept {
        const auto squaredTolerance = collisionTolerance * collisionTolerance;
        return preferredNormal.finite() && preferredNormal.normalized() != Vec3{}
               && std::isfinite(collisionTolerance) && collisionTolerance > 0
               && std::isfinite(squaredTolerance) && squaredTolerance > 0
               && std::isfinite(penetrationTolerance) && penetrationTolerance > 0 && penetrationTolerance < 1;
    }
};

enum class PhysicsTerrainContactStatus {
    unavailable,
    invalidRequest,
    unrepresentableInput,
    unrepresentableResult,
    noOverlap,
    overlap,
};

// Fresh geometric query against the actual terrain/body shapes at the current
// serialized pose, with zero speculative separation. This is not a solver
// impulse, a slope/grounded classification, or permission for a future step.
// noOverlap means no accepted nonnegative-depth hit at the requested accuracy;
// it does not turn the absence of a hit into a physical unsupported-state grant.
struct PhysicsTerrainContactObservation {
    PhysicsTerrainContactStatus status{PhysicsTerrainContactStatus::unavailable};
    Vec3 position{};
    Vec3 normal{};
    float penetration{};

    [[nodiscard]] bool observed() const noexcept {
        return status == PhysicsTerrainContactStatus::noOverlap || status == PhysicsTerrainContactStatus::overlap;
    }
};

} // namespace rgn::test_lab
