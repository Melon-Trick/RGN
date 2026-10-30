#pragma once

#include <rgn/navigation/foundation/navigation_types.h>

#include <cstddef>
#include <cstdint>

namespace rgn::test_lab {

struct PhysicsState {
    Vec3 position{};
    Vec3 velocity{};
    Vec3 obstaclePosition{};
    std::size_t obstacleContacts{};
    // Cumulative added contact manifolds with the shared terrain, not a support normal.
    std::size_t terrainContacts{};
    bool active{};

    [[nodiscard]] bool finite() const noexcept;
};

// Synchronous facts from the initialized actuator and its actual backend body.
// A value copy retains no body/World. This is neither a contact prediction nor
// a capability/source-validity certificate for a later step or another World.
// A failed update can leave an observed nonfinite velocity: do not replace it
// with a default or infer support from the separate cumulative contact count.
struct PhysicsActuationObservation {
    Vec3 velocity{};
    Vec3 worldGravity{};
    float gravityFactor{};
    float linearDamping{};
    float inverseMass{};
    float maximumLinearVelocity{};
    // User-owned servo inputs; inverseMass is the backend's stored reciprocal,
    // not a new mass inferred by inverting its rounded representation.
    float actuatorMass{};
    float maximumAcceleration{};
    // Actual retained backend force before this request's proposal is added.
    Vec3 accumulatedForce{};
};

enum class PhysicsStepPhase { rejected, completed };

enum class PhysicsStepFailure {
    none,
    invalidRequest,
    unavailableBody,
    invalidDampingResponse,
    unrepresentableVelocity,
    unrepresentableForce,
    backendUpdate,
    nonfiniteObservation,
    unrepresentableObstacle,
    unrepresentableResponse
};

// A completed backend call consumes its requested interval even on failure.
// Rejected requests consume zero and retain the preceding observation. The
// snapshot is factual, not a collision certificate; inspect finite() separately.
// Backend bits preserve the owning Jolt diagnostic without exposing its types.
struct PhysicsStepResult {
    PhysicsStepPhase phase{PhysicsStepPhase::rejected};
    PhysicsStepFailure failure{PhysicsStepFailure::none};
    PhysicsState observation;
    double elapsedSeconds{};
    std::uint32_t backendErrorBits{};

    [[nodiscard]] bool completed() const noexcept { return phase == PhysicsStepPhase::completed; }
    [[nodiscard]] bool succeeded() const noexcept {
        return completed() && failure == PhysicsStepFailure::none;
    }
};

} // namespace rgn::test_lab
