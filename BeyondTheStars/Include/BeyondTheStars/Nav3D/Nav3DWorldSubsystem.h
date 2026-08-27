#pragma once

#include <BeyondTheStars/Nav3D/Nav3DVolumeIDSystem.h>
#include <BeyondTheStars/Nav3D/Pathfinding/Core/Nav3DPathCoordinator.h>
#include <BeyondTheStars/Nav3D/Raycasting/Nav3DMultiChunkRaycaster.h>

#include <memory>
#include <shared_mutex>
#include <vector>

namespace beyond_the_stars {

class Nav3DWorldSubsystem final {
public:
    [[nodiscard]] bool registerVolume(std::shared_ptr<Volume> volume);
    [[nodiscard]] bool unregisterVolume(VolumeId id);
    void clear();

    [[nodiscard]] std::shared_ptr<Volume> volume(VolumeId id) const;
    [[nodiscard]] std::shared_ptr<Volume> volumeAt(Vec3 position) const;
    [[nodiscard]] std::vector<VolumeId> volumeIds() const;
    [[nodiscard]] std::vector<std::shared_ptr<Volume>> snapshot() const;

    [[nodiscard]] PathResult findPath(
        Vec3 start, Vec3 goal, const QueryOptions& options = {},
        float maximumInterVolumeGap = 0.0F) const;
    [[nodiscard]] MultiChunkRaycastHit raycast(
        Vec3 start, Vec3 end, float radius = 0.0F,
        bool collectTraversal = false) const;

private:
    mutable std::shared_mutex mutex_;
    std::vector<std::shared_ptr<Volume>> volumes_;
    Nav3DVolumeIDSystem ids_;
};

} // namespace beyond_the_stars
