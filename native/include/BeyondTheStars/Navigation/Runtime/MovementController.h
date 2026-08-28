#pragma once

#include <BeyondTheStars/Navigation/Runtime/AgentProfile.h>
#include <BeyondTheStars/Navigation/Pathfinding/Following/NavigationPathFollower.h>

namespace beyond_the_stars {

struct MovementControllerSettings {
    float waypointTolerance{0.25F};
    float lookAheadDistance{2.0F};
    float slowdownDistance{2.0F};

    [[nodiscard]] bool valid() const noexcept;
};

struct MovementState {
    Vec3 position{};
    Vec3 velocity{};
    Vec3 acceleration{};
    Vec3 forward{1.0F, 0.0F, 0.0F};
    Vec3 up{0.0F, 0.0F, 1.0F};

    [[nodiscard]] bool valid() const noexcept;
};

struct MovementCommand {
    Vec3 desiredDirection{};
    Vec3 desiredVelocity{};
    Vec3 desiredAcceleration{};
    Vec3 desiredJerk{};
    Vec3 desiredForward{};
    Vec3 desiredUp{};
    Vec3 target{};
    float desiredSpeed{};
    float remainingDistance{};
    std::size_t pathPointIndex{};
    bool reachedPathEnd{};
    bool valid{};
};

class MovementController final {
public:
    explicit MovementController(
        NavigationAgentProfile agent = {},
        MovementControllerSettings settings = {});

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] bool setPath(Path path);
    void clear() noexcept;
    [[nodiscard]] bool hasPath() const noexcept { return follower_.hasPath(); }
    [[nodiscard]] const Path& path() const noexcept { return follower_.path(); }
    [[nodiscard]] const NavigationAgentProfile& agent() const noexcept {
        return agent_;
    }
    [[nodiscard]] MovementCommand update(
        const MovementState& state, float deltaTime);

private:
    NavigationAgentProfile agent_;
    MovementControllerSettings settings_;
    NavigationPathFollower follower_;
};

} // namespace beyond_the_stars
