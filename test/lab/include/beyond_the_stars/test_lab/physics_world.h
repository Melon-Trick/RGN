#pragma once

#include <beyond_the_stars/test_lab/scenario.h>

#include <cstddef>
#include <memory>
#include <string>

namespace beyond_the_stars::test_lab {

class Terrain;

struct PhysicsState {
    Vec3 position{};
    Vec3 velocity{};
    Vec3 obstaclePosition{};
    std::size_t obstacleContacts{};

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

    [[nodiscard]] bool initialize(
        const Terrain& terrain, const Scenario& scenario, Vec3 start);
    [[nodiscard]] bool step(
        Vec3 desiredVelocity, float simulationTime, float deltaTime);
    [[nodiscard]] PhysicsState state() const noexcept;
    [[nodiscard]] const std::string& error() const noexcept;

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};

} // namespace beyond_the_stars::test_lab
