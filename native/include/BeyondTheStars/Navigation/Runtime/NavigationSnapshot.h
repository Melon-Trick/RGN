#pragma once

#include <BeyondTheStars/Navigation/Pathfinding/Core/NavigationPathCoordinator.h>
#include <BeyondTheStars/Navigation/Raycasting/NavigationMultiChunkRaycaster.h>
#include <BeyondTheStars/Navigation/Runtime/NavigationConnectivityGraph.h>

#include <cstdint>
#include <memory>
#include <vector>

namespace beyond_the_stars {

class VolumeRegistry;

struct NavigationSnapshotVolume {
    VolumeId id{};
    std::uint64_t revision{};
    Aabb bounds{};
};

class NavigationSnapshot final {
public:
    [[nodiscard]] std::uint64_t generation() const noexcept { return generation_; }
    [[nodiscard]] const std::vector<NavigationSnapshotVolume>& manifest() const noexcept {
        return manifest_;
    }
    [[nodiscard]] std::size_t volumeCount() const noexcept { return volumes_.size(); }
    [[nodiscard]] PathResult findPath(
        Vec3 start, Vec3 goal, const QueryOptions& options = {},
        float maximumInterVolumeGap = 0.0F) const;
    [[nodiscard]] MultiChunkRaycastHit raycast(
        Vec3 start, Vec3 end, float radius = 0.0F,
        bool collectTraversal = false) const;

private:
    friend class VolumeRegistry;
    NavigationSnapshot(std::uint64_t generation,
                       std::vector<std::shared_ptr<const Volume>> volumes);

    std::uint64_t generation_{};
    std::vector<std::shared_ptr<const Volume>> volumes_;
    std::vector<NavigationSnapshotVolume> manifest_;
    NavigationConnectivityGraph connectivityGraph_;
};

} // namespace beyond_the_stars
