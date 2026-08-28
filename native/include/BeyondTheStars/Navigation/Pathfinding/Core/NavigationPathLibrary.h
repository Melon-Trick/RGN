#pragma once

#include <BeyondTheStars/Navigation/Pathfinding/Core/NavigationPathCoordinator.h>

namespace beyond_the_stars {

class NavigationPathLibrary final {
public:
    [[nodiscard]] static PathResult findPath(
        const Volume& volume, Vec3 start, Vec3 goal, const QueryOptions& options = {});
    [[nodiscard]] static PathResult findPath(
        std::span<const std::shared_ptr<Volume>> volumes, Vec3 start, Vec3 goal,
        const QueryOptions& options = {}, float maximumInterVolumeGap = 0.0F);
    [[nodiscard]] static PathResult findPath(
        std::span<const std::shared_ptr<const Volume>> volumes, Vec3 start,
        Vec3 goal, const QueryOptions& options = {},
        float maximumInterVolumeGap = 0.0F);
};

} // namespace beyond_the_stars
