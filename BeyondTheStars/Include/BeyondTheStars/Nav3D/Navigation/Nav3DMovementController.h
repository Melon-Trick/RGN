#pragma once

#include <BeyondTheStars/Nav3D/Navigation/Nav3DNavigationTypes.h>
#include <BeyondTheStars/Nav3D/Pathfinding/Following/Nav3DPathFollower.h>

namespace beyond_the_stars {

struct Nav3DMovementControllerSettings {
    float waypointTolerance{0.25F};
    float lookAheadDistance{2.0F};
    float slowdownDistance{2.0F};

    [[nodiscard]] bool valid() const noexcept;
};

struct Nav3DMovementState {
    Vec3 position{};
    Vec3 velocity{};
    Vec3 forward{1.0F, 0.0F, 0.0F};
    Vec3 up{0.0F, 0.0F, 1.0F};

    [[nodiscard]] bool valid() const noexcept;
};

struct Nav3DMovementCommand {
    Vec3 desiredDirection{};
    Vec3 desiredVelocity{};
    Vec3 desiredAcceleration{};
    Vec3 desiredForward{};
    Vec3 desiredUp{};
    Vec3 target{};
    float desiredSpeed{};
    float remainingDistance{};
    std::size_t pathPointIndex{};
    bool reachedPathEnd{};
    bool valid{};
};

class Nav3DMovementController final {
public:
    explicit Nav3DMovementController(
        NavigationAgentProfile agent = {},
        Nav3DMovementControllerSettings settings = {});

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] bool setPath(Path path);
    void clear() noexcept;
    [[nodiscard]] bool hasPath() const noexcept { return follower_.hasPath(); }
    [[nodiscard]] const Path& path() const noexcept { return follower_.path(); }
    [[nodiscard]] const NavigationAgentProfile& agent() const noexcept {
        return agent_;
    }
    [[nodiscard]] Nav3DMovementCommand update(
        const Nav3DMovementState& state, float deltaTime);

private:
    NavigationAgentProfile agent_;
    Nav3DMovementControllerSettings settings_;
    Nav3DPathFollower follower_;
};

} // namespace beyond_the_stars
