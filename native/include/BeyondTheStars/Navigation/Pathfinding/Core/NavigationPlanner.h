#pragma once

#include <BeyondTheStars/Navigation/Foundation/NavigationTopology.h>
#include <BeyondTheStars/Navigation/Pathfinding/Core/NavigationPathingTypes.h>

#include <memory>
#include <span>

namespace beyond_the_stars {

class Volume;

// Single direct-query facade. Algorithm selection belongs to QueryOptions;
// reusable application policies are compiled through the registries.
class NavigationPlanner final {
public:
    [[nodiscard]] static PathResult findPath(
        const Volume& volume, Vec3 start, Vec3 goal,
        const QueryOptions& options = {});
    [[nodiscard]] static PathResult findPath(
        std::span<const std::shared_ptr<Volume>> volumes,
        Vec3 start, Vec3 goal, const QueryOptions& options = {},
        float maximumInterVolumeGap = 0.0F);
    [[nodiscard]] static PathResult findPath(
        std::span<const std::shared_ptr<const Volume>> volumes,
        Vec3 start, Vec3 goal, const QueryOptions& options = {},
        float maximumInterVolumeGap = 0.0F);
    [[nodiscard]] static PathResult findPathAlongRoute(
        std::span<const std::shared_ptr<Volume>> volumes,
        Vec3 start, Vec3 goal, const NavigationRoute& route,
        const QueryOptions& options = {});
    [[nodiscard]] static PathResult findPathAlongRoute(
        std::span<const std::shared_ptr<const Volume>> volumes,
        Vec3 start, Vec3 goal, const NavigationRoute& route,
        const QueryOptions& options = {});
};

} // namespace beyond_the_stars
