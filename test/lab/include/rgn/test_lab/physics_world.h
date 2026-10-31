#pragma once

#include <rgn/test_lab/physics/step.h> // IWYU pragma: export
#include <rgn/test_lab/physics/terrain_contact.h>
#include <rgn/test_lab/scenario.h>

#include <memory>
#include <optional>
#include <string>

namespace rgn::test_lab {

class Terrain;
namespace physics_detail {
struct JoltPhysicsContext;
class PhysicsWorldAttempt;
} // namespace physics_detail

class PhysicsWorld final {
public:
    PhysicsWorld();
    ~PhysicsWorld();
    // Transfer the same bodies without a physical step. Pending physical source
    // preparations are invalidated,including a later move back to this facade.
    PhysicsWorld(PhysicsWorld&&) noexcept;
    PhysicsWorld& operator=(PhysicsWorld&&) noexcept;
    PhysicsWorld(const PhysicsWorld&) = delete;
    PhysicsWorld& operator=(const PhysicsWorld&) = delete;

    // Snapshot the validated agent/obstacle settings and pin immutable terrain.
    // Caller inputs may be reassigned/destroyed after this synchronous call;
    // serialize their mutation during the call and all calls on this World.
    // Initialize between steps. Prepare a private world first:
    // refusal/exception retains the previous bodies/observation/configuration.
    // Success replaces the world without consuming physical time. No state is
    // shared between their execution authorities and no live setting is reread.
    // Valid scalar settings still require representable backend quantities,
    // including Jolt's binary32 inverse mass and local/translated agent/obstacle
    // bounds (endpoints, center and size); refusal never clamps the input.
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
    // obstacle target must also retain representable backend bounds before any
    // command is applied; a finite position alone is not that certificate. Every
    // completed Jolt update refreshes actual body/contact observations, including
    // on failure: false is not a physics rollback or a collision certificate.
    // Force/drag/clamp translation and bounds must also be representable before
    // mutation, using the actual accumulated force. This free-stage numerical
    // admission predicts neither contact impulses nor their position corrections.
    [[nodiscard]] bool step(Vec3 desiredVelocity, float simulationTime, float deltaTime);
    // Same single execution as step(), with explicit outcome/observation/time.
    // Choose one entry point per request; step() is its boolean compatibility
    // adapter. No implicit retry, rollback, renewal or interval refund.
    [[nodiscard]] PhysicsStepResult
    stepWithReceipt(Vec3 desiredVelocity, float simulationTime, float deltaTime);
    [[nodiscard]] PhysicsState state() const noexcept;
    // Read the same actuator/body inputs consumed by step's pure force proposal.
    // Call between serialized steps; no mutation, Update, allocation or retained
    // body borrow. Absence means no observable initialized agent. A copy can be
    // kept for diagnostics after this World dies, but grants no future admission
    // or contact/support prediction and is not refreshed by a later step/reset.
    [[nodiscard]] std::optional<PhysicsActuationObservation> actuationObservation() const;
    // Explicit synchronous read: no Update, wake-up or implicit query per step.
    // Uses pinned backend shapes at their actual poses, including sleeping bodies;
    // dynamic obstacles are outside this terrain-only predicate. No body lock or
    // borrow escapes. Serialize with every World mutation. The returned value
    // carries no future validity/terrain admission or external physics authority.
    [[nodiscard]] PhysicsTerrainContactObservation
    terrainContact(const PhysicsTerrainContactQuery& query) const;
    // Borrowed until the next mutating World call; copy for retained diagnostics.
    [[nodiscard]] const std::string& error() const noexcept;

private:
    friend class physics_detail::PhysicsWorldAttempt;
    std::unique_ptr<physics_detail::JoltPhysicsContext> implementation_;
};

} // namespace rgn::test_lab
