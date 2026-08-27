#pragma once

#include <BeyondTheStars/Nav3D/Pathfinding/Core/Nav3DVolumePathfinder.h>

#include <memory>
#include <span>

namespace beyond_the_stars {

class Nav3DPathCoordinator final {
public:
    [[nodiscard]] PathResult find(
        std::span<const std::shared_ptr<Volume>> volumes, Vec3 start, Vec3 goal,
        const QueryOptions& options = {}, float maximumInterVolumeGap = 0.0F) const;
};

} // namespace beyond_the_stars
