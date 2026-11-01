#pragma once

#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>

#include <cmath>
#include <optional>

namespace rgn::test_lab::physics_detail {
// Free-body inverse of the existing force servo, from OWNED captured facts.
// Let r=actuatorMass*inverseMass, q=1-damping*dt, b=gravity+pendingForce/mass.
// Before contacts/clamps its response is r*request + q*((1-r)*v + dt*b).
// Propose a request for the observed source velocity. All gravity/damping/mass
// data come from the capture; never infer mass by inverting its rounded stored
// reciprocal. No gravity compensation is added to the actual servo itself.
// Rounding, force/velocity clamps and contacts can invalidate this proposal:
// replay/native/support/admission remain mandatory and independent.
// For K=3 axes: O(K) arithmetic/stack, no allocation, callbacks or retained
// state; provider/replay/locking/allocation/reclamation costs are excluded.
[[nodiscard]] inline std::optional<Vec3>
proposeServoSourceVelocity(const PhysicsActuationObservation& source, float interval) noexcept {
    const float attenuation = 1 - source.linearDamping * interval;
    const float gain = source.actuatorMass * source.inverseMass;
    if (!std::isfinite(interval) || interval <= 0 || !source.velocity.finite()
        || !source.worldGravity.finite() || !source.accumulatedForce.finite()
        || !std::isfinite(source.actuatorMass) || source.actuatorMass <= 0
        || !std::isfinite(source.inverseMass) || source.inverseMass <= 0
        || !std::isfinite(source.gravityFactor) || !std::isfinite(attenuation) || attenuation <= 0
        || !std::isfinite(gain) || gain <= 0)
        return std::nullopt;
    const auto passive =
        source.worldGravity * source.gravityFactor + source.accumulatedForce * source.inverseMass;
    const auto request =
        (source.velocity - (source.velocity * (1 - gain) + passive * interval) * attenuation)
        / gain;
    return request.finite() ? std::optional<Vec3>{request} : std::nullopt;
}
} // namespace rgn::test_lab::physics_detail
