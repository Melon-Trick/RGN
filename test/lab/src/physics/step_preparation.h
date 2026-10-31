#pragma once

#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/obstacle_motion.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/physics/velocity_servo.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>

#include <concepts>
#include <variant>

namespace rgn::test_lab::physics_detail {

// One serialized request borrows the initialized source and its fresh observation.
// The owner validates the public request first and prevents source/body mutation
// through preparation and application. No view/reference escapes this operation.
// Absolute source time is supplied by the caller, never reconstructed from pose
// or advanced here. A future isolated branch must supply its own matching source,
// solver state, clock and bounded workspace; this view does not grant that ability.
struct PhysicsStepSource {
    const PhysicsActuationObservation& actuator;
    Vec3 position;
    const Terrain& terrain;
    const ObstacleSettings& obstacle;
};

struct PhysicsStepRequest {
    Vec3 desiredVelocity;
    float simulationTime;
    float interval;
};

// Backend-independent private command values, not a response prediction. Prepared
// only for immediate consumption in the same owner's serialized call; no retained
// capability, cross-world publication, execution authority or contact certificate.
struct PreparedPhysicsStep {
    Vec3 force;
    Vec3 obstaclePosition;
    bool activate;
    float interval;
};

struct PhysicsStepRefusal {
    PhysicsStepFailure cause;
    const char* message;
};

using PhysicsStepPreparation = std::variant<PreparedPhysicsStep, PhysicsStepRefusal>;

// Consumer-sized, synchronous read-only admission contract. Implementations may
// inspect pinned/serialized backend shapes, but never mutate bodies or retain
// input borrows. Calls occur in order: response at most once, then obstacle at
// most once. Refusal short-circuits; exceptions propagate without retry or apply.
// Backend locking/traversal/allocation costs remain explicit implementation costs.
template <class T>
concept PhysicsStepAdmission =
    requires(const T& admission, const PhysicsStepSource& source, Vec3 value, float interval) {
        { admission.response(source, value, interval) } -> std::same_as<bool>;
        { admission.obstacle(value) } -> std::same_as<bool>;
    };

// Shared servo -> response admission -> obstacle proposal -> bounds admission.
// For D=3, O(D) arithmetic/stack plus the existing terrain lookup and two admission
// calls; no own allocation, retained state, host Update or publication. Sampling,
// backend callbacks/locks and their allocations/destruction are excluded from
// this local bound. Preserve binary32 operation/refusal order; no optimization.
template <PhysicsStepAdmission Admission>
[[nodiscard]] PhysicsStepPreparation preparePhysicsStep(const PhysicsStepSource& source,
                                                        const PhysicsStepRequest& request,
                                                        const Admission& admission) {
    const auto& observed = source.actuator;
    const auto servo = prepareVelocityServo(observed.velocity,
                                            request.desiredVelocity,
                                            observed.linearDamping,
                                            observed.maximumAcceleration,
                                            observed.actuatorMass,
                                            request.interval);
    if (!servo.prepared())
        return PhysicsStepRefusal{servo.failure, servo.message};
    if (!admission.response(source, servo.force, request.interval))
        return PhysicsStepRefusal{
            PhysicsStepFailure::unrepresentableResponse,
            "linear actuator response or free bounds are not representable in Jolt"};
    const auto movingObstacle = sampleObstaclePosition(
        source.terrain, source.obstacle, request.simulationTime + request.interval);
    if (!admission.obstacle(movingObstacle))
        return PhysicsStepRefusal{PhysicsStepFailure::unrepresentableObstacle,
                                  "obstacle step position or bounds are not representable in Jolt"};
    return PreparedPhysicsStep{
        servo.force, movingObstacle, request.desiredVelocity != Vec3{}, request.interval};
}
} // namespace rgn::test_lab::physics_detail
