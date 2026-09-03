#pragma once

#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>

#include <cstddef>
#include <vector>

namespace beyond_the_stars {

/// Kinematic limits and waypoint tolerances for discrete path following.
struct NavigationPathFollowerSettings {
    float waypointTolerance{0.25F};
    float lookAheadDistance{2.0F};
    float maximumSpeed{2.0F};
    float maximumAcceleration{8.0F};
    float slowdownDistance{2.0F};

    [[nodiscard]] bool valid() const noexcept;
};

/// Engine-neutral velocity and facing target for one follow step.
struct NavigationDesiredMotion {
    Vec3 velocity{};
    Vec3 direction{};
    Vec3 facingDirection{};
    Vec3 acceleration{};
    Vec3 target{};
    float speed{};
    float remainingDistance{};
    std::size_t pathPointIndex{};
    bool reachedPathEnd{};
    bool hasFacingDirection{};
    bool valid{};
};

/// Stateful look-ahead follower for a discrete Path.
class NavigationPathFollower final {
public:
    /// Constructs an empty follower with owned settings.
    explicit NavigationPathFollower(NavigationPathFollowerSettings settings = {});

    [[nodiscard]] bool setPath(Path path);
    void clear() noexcept;
    [[nodiscard]] bool hasPath() const noexcept {
        return !path_.points.empty();
    }
    [[nodiscard]] const Path& path() const noexcept {
        return path_;
    }
    [[nodiscard]] std::size_t cursor() const noexcept {
        return cursor_;
    }
    [[nodiscard]] const NavigationPathFollowerSettings& settings() const noexcept {
        return settings_;
    }

    [[nodiscard]] NavigationDesiredMotion
    follow(Vec3 position, Vec3 currentVelocity, float deltaTime);
    [[nodiscard]] float remainingDistance(Vec3 position) const noexcept;

private:
    NavigationPathFollowerSettings settings_;
    Path path_;
    std::vector<float> distanceToEnd_;
    std::size_t cursor_{};
};

} // namespace beyond_the_stars
