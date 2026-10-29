#pragma once

#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>

#include <cmath>

namespace rgn::test_lab {

/// Pure force proposal; only the host can apply it or publish an observation.
/// Failure grants no force. Diagnostic text is borrowed static storage, never
/// an authority or a branch key; consumers use the typed failure instead.
struct VelocityServoPreparation {
    Vec3 force{};
    PhysicsStepFailure failure{PhysicsStepFailure::invalidRequest};
    const char* message{};

    [[nodiscard]] bool prepared() const noexcept { return failure == PhysicsStepFailure::none; }
};

/// Borrow validated positive mass/step and nonnegative acceleration from their
/// owning scenario, and the actual velocity/damping observed by the host.
/// Prepare the existing bounded force servo without reading/mutating any body.
/// Jolt applies (v + dt * (force/mass + gravity)) * (1 - damping*dt): only the
/// observed passive drag is inverted here. Gravity, contacts and solver clamps
/// remain disturbances; this proposal is not a prediction/contact certificate.
/// Preserve the original binary32 operation order, force cap and typed refusals.
/// For D=3: O(D) time/O(D) stack, zero retained state/allocation/callback or I/O.
/// Body locks, host integration/jobs/allocations, certification, publication and
/// reclamation have separate owners/costs. No CPU/asymptotic improvement claimed.
[[nodiscard]] inline VelocityServoPreparation prepareVelocityServo(Vec3 currentVelocity,
                                                                  Vec3 desiredVelocity,
                                                                  float damping,
                                                                  float maximumAcceleration,
                                                                  float mass,
                                                                  float deltaTime) noexcept {
    const float attenuation = 1.F - damping * deltaTime;
    if (!std::isfinite(attenuation) || attenuation <= 0)
        return {{}, PhysicsStepFailure::invalidDampingResponse,
                "velocity servo interval has no invertible damping response"};
    auto velocityDelta = desiredVelocity / attenuation - currentVelocity;
    if (!velocityDelta.finite())
        return {{}, PhysicsStepFailure::unrepresentableVelocity,
                "velocity servo request is not representable"};
    const auto maximumDelta = maximumAcceleration * deltaTime;
    const auto deltaLength = velocityDelta.length();
    if (deltaLength > maximumDelta && deltaLength > 0.0F)
        velocityDelta *= maximumDelta / deltaLength;
    const auto force = velocityDelta * (mass / deltaTime);
    if (!force.finite())
        return {{}, PhysicsStepFailure::unrepresentableForce,
                "velocity servo force is not representable"};
    return {force, PhysicsStepFailure::none, nullptr};
}

} // namespace rgn::test_lab
