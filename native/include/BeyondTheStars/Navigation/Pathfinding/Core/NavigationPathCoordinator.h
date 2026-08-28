#pragma once

#include <BeyondTheStars/Navigation/Pathfinding/Core/NavigationVolumePathfinder.h>

#include <memory>
#include <span>

namespace beyond_the_stars {

class NavigationPathCoordinator final {
public:
    [[nodiscard]] PathResult find(
        std::span<const std::shared_ptr<Volume>> volumes, Vec3 start, Vec3 goal,
        const QueryOptions& options = {}, float maximumInterVolumeGap = 0.0F,
        std::span<const VolumeId> preferredVolumeRoute = {}) const;
    [[nodiscard]] PathResult find(
        std::span<const std::shared_ptr<const Volume>> volumes, Vec3 start,
        Vec3 goal, const QueryOptions& options = {},
        float maximumInterVolumeGap = 0.0F,
        std::span<const VolumeId> preferredVolumeRoute = {}) const;
};

} // namespace beyond_the_stars
