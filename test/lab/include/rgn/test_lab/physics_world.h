#pragma once

#include <rgn/test_lab/scenario.h>

#include <cstddef>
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
    [[nodiscard]] bool step(Vec3 desiredVelocity, float simulationTime, float deltaTime);
    [[nodiscard]] PhysicsState state() const noexcept;
    [[nodiscard]] const std::string& error() const noexcept;

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};

} // namespace rgn::test_lab
