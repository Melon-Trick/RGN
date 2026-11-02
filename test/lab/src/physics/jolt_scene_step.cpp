#include <rgn/test_lab/physics/step.h>

#include <cstdint>
#include <optional>
#include <span>

#include "context.h"
#include "jolt_context.h"
#include "jolt_coordinates.h"
#include "observation/jolt.h"
#include "step_preparation.h"

// Jolt's prelude precedes narrower headers.
// clang-format off
#include <Jolt/Jolt.h> // IWYU pragma: keep
// clang-format on
#include <Jolt/Math/Quat.h>
#include <Jolt/Physics/Body/BodyInterface.h>
#include <Jolt/Physics/EActivation.h>
#include <Jolt/Physics/EPhysicsUpdateError.h>
#include <Jolt/Physics/PhysicsSystem.h>

namespace rgn::test_lab::physics_detail {
// Private backend view: owns no body, allocator, source or additional lease.
// The Context remains the sole physical owner. Preserve command order, source
// invalidations, collision-step count and error/observation semantics exactly.
struct JoltPhysicsContext::SceneStepBackend {
    JoltPhysicsContext& owner;
    std::span<const PreparedJoltBodyForce> extras;
    void invalidate() {
        owner.invalidateSource();
    }
    void stage(const PreparedPhysicsStep& command) {
        auto& bodies = owner.scene.physics.GetBodyInterface();
        if (!extras.empty()) {
            for (const auto& extra : extras)
                bodies.AddForce(extra.body,
                                toPhysicsVector(extra.force),
                                extra.activate ? JPH::EActivation::Activate
                                               : JPH::EActivation::DontActivate);
            // Preserve the former extra-stage invalidation followed by the
            // primary-stage invalidation, including zero-force requests.
            owner.invalidateSource();
        }
        bodies.MoveKinematic(owner.body.obstacleBody,
                             toPhysics(command.obstaclePosition),
                             JPH::Quat::sIdentity(),
                             command.interval);
        // Zero target brakes without resetting the solver's sleep timer. A
        // nonzero target wakes the body; contacts keep ordinary wake-up rules.
        // No pose, velocity or acceleration is rounded or overwritten.
        bodies.AddForce(owner.body.agentBody,
                        toPhysicsVector(command.force),
                        command.activate ? JPH::EActivation::Activate
                                         : JPH::EActivation::DontActivate);
    }
    JPH::EPhysicsUpdateError update(float interval) {
        return owner.scene.advance(interval);
    }
    PhysicsStepResult complete(JPH::EPhysicsUpdateError updateError, float interval) {
        owner.observe();
        PhysicsStepResult result{PhysicsStepPhase::completed,
                                 PhysicsStepFailure::none,
                                 owner.state,
                                 static_cast<double>(interval),
                                 static_cast<std::uint32_t>(updateError)};
        if (updateError != JPH::EPhysicsUpdateError::None) {
            owner.error = "Jolt reported a physics update error";
            result.failure = PhysicsStepFailure::backendUpdate;
        } else if (!result.observation.finite()) {
            owner.error = "physics observation is not finite";
            result.failure = PhysicsStepFailure::nonfiniteObservation;
        }
        return result;
    }
};
PhysicsStepResult JoltPhysicsContext::applyStep(const PreparedPhysicsStep& command) {
    // Invalidate before physical writes, including a later throw or completed
    // error. Contact callbacks do not mutate this serialized source revision.
    return applyStep(command, {});
}
PhysicsStepResult JoltPhysicsContext::applyStep(const PreparedPhysicsStep& command,
                                                std::span<const PreparedJoltBodyForce> extras) {
    SceneStepBackend backend{*this, extras};
    return applyPhysicsSceneStep(backend, command);
}

std::optional<PhysicsActuationObservation> JoltPhysicsContext::actuationObservation() const {
    if (!initialized)
        return std::nullopt;
    return actuationObservation(
        {body.agentBody, body.settings.mass, body.settings.maximumAcceleration});
}
std::optional<PhysicsActuationObservation>
JoltPhysicsContext::actuationObservation(const JoltBodyObservationBinding& binding) const {
    return initialized ? readJoltActuationObservation(scene.physics, binding) : std::nullopt;
}
} // namespace rgn::test_lab::physics_detail
