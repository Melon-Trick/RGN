#pragma once

#include <rgn/test_lab/scenario.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>

namespace rgn::test_lab {

class Terrain;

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

enum class PhysicsStepPhase { rejected, completed };

enum class PhysicsStepFailure {
    none,
    invalidRequest,
    unavailableBody,
    invalidDampingResponse,
    unrepresentableVelocity,
    unrepresentableForce,
    backendUpdate,
    nonfiniteObservation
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

class PhysicsWorld final {
public:
    PhysicsWorld();
    ~PhysicsWorld();
    PhysicsWorld(PhysicsWorld&&) noexcept;
    PhysicsWorld& operator=(PhysicsWorld&&) noexcept;
    PhysicsWorld(const PhysicsWorld&) = delete;
    PhysicsWorld& operator=(const PhysicsWorld&) = delete;

    [[nodiscard]] bool initialize(const Terrain& terrain, const Scenario& scenario, Vec3 start);
    // Explicit host permission, not an immediate stop. Jolt owns its sleep timer,
    // contact response and wake-up. Legacy initialization keeps sleeping disabled.
    // Synchronous: call between steps; failure leaves the body unchanged.
    [[nodiscard]] bool allowSleeping(bool allowed);
    // Bounded force servo, compensating the body's observed passive linear damping.
    // Gravity, contacts, solver clamps and rounding remain physical disturbances;
    // the acceleration limit bounds actuator force/mass, not total contact acceleration.
    // Non-invertible damping intervals or unrepresentable forces refuse before applying
    // force/moving the obstacle and preserves the previous observation. Every
    // completed Jolt update refreshes actual body/contact observations, including
    // on failure: false is not a physics rollback or a collision certificate.
    [[nodiscard]] bool step(Vec3 desiredVelocity, float simulationTime, float deltaTime);
    // Same single execution as step(), with explicit outcome/observation/time.
    // Choose one entry point per request; step() is its boolean compatibility
    // adapter. No implicit retry, rollback, renewal or interval refund.
    [[nodiscard]] PhysicsStepResult stepWithReceipt(Vec3 desiredVelocity, float simulationTime, float deltaTime);
    [[nodiscard]] PhysicsState state() const noexcept;
    [[nodiscard]] const std::string& error() const noexcept;

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};

} // namespace rgn::test_lab
