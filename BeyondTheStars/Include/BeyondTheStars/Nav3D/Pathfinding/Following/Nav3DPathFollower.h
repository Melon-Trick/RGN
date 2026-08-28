#pragma once

#include <BeyondTheStars/Nav3D/Pathfinding/Core/Nav3DPathingTypes.h>

#include <cstddef>

namespace beyond_the_stars {

struct Nav3DPathFollowerSettings {
    float waypointTolerance{0.25F};
    float lookAheadDistance{2.0F};
    float maximumSpeed{2.0F};
    float maximumAcceleration{8.0F};
    float slowdownDistance{2.0F};

    [[nodiscard]] bool valid() const noexcept;
};

struct Nav3DDesiredMotion {
    Vec3 velocity{};
    Vec3 direction{};
    Vec3 acceleration{};
    Vec3 target{};
    float speed{};
    float remainingDistance{};
    std::size_t pathPointIndex{};
    bool reachedPathEnd{};
    bool valid{};
};

class Nav3DPathFollower final {
public:
    explicit Nav3DPathFollower(Nav3DPathFollowerSettings settings = {});

    [[nodiscard]] bool setPath(Path path);
    void clear() noexcept;
    [[nodiscard]] bool hasPath() const noexcept { return !path_.points.empty(); }
    [[nodiscard]] const Path& path() const noexcept { return path_; }
    [[nodiscard]] std::size_t cursor() const noexcept { return cursor_; }
    [[nodiscard]] const Nav3DPathFollowerSettings& settings() const noexcept {
        return settings_;
    }

    [[nodiscard]] Nav3DDesiredMotion follow(
        Vec3 position, Vec3 currentVelocity, float deltaTime);
    [[nodiscard]] float remainingDistance(Vec3 position) const noexcept;

private:
    Nav3DPathFollowerSettings settings_;
    Path path_;
    std::size_t cursor_{};
};

} // namespace beyond_the_stars
