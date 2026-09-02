#pragma once

#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/raycasting/navigation_multi_chunk_raycaster.h>

#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

namespace beyond_the_stars {

class Volume;
class VolumeRegistry;

/// Lightweight immutable manifest entry for one captured volume.
struct NavigationSnapshotVolume {
    VolumeId id{};
    std::uint64_t revision{};
    Aabb bounds{};
    float voxelSize{};
};

/// Immutable, thread-safe view of a published navigation world generation.
///
/// Snapshots retain the exact volume objects and portals captured by VolumeRegistry, allowing
/// asynchronous queries to complete consistently while a newer world is being published.
class NavigationSnapshot final {
public:
    NavigationSnapshot(const NavigationSnapshot&) = delete;
    NavigationSnapshot& operator=(const NavigationSnapshot&) = delete;
    NavigationSnapshot(NavigationSnapshot&&) = delete;
    NavigationSnapshot& operator=(NavigationSnapshot&&) = delete;
    ~NavigationSnapshot();
    [[nodiscard]] std::uint64_t generation() const noexcept;
    [[nodiscard]] const std::vector<NavigationSnapshotVolume>& manifest() const noexcept;
    [[nodiscard]] std::size_t volumeCount() const noexcept;
    [[nodiscard]] std::optional<NavigationSnapshotVolume> volume(VolumeId id) const;
    [[nodiscard]] std::optional<VolumeId> volumeAt(Vec3 position) const;
    [[nodiscard]] PathResult findPath(Vec3 start,
                                      Vec3 goal,
                                      const QueryOptions& options = {},
                                      float maximumInterVolumeGap = 0.0F) const;
    [[nodiscard]] MultiChunkRaycastHit
    raycast(Vec3 start, Vec3 end, float radius = 0.0F, bool collectTraversal = false) const;

private:
    friend class VolumeRegistry;
    NavigationSnapshot(std::uint64_t generation,
                       std::vector<std::shared_ptr<const Volume>> volumes);
    NavigationSnapshot(std::uint64_t generation,
                       std::vector<std::shared_ptr<const Volume>> volumes,
                       std::vector<NavigationPortal> portals);

    struct Impl;
    std::unique_ptr<const Impl> impl_;
};

} // namespace beyond_the_stars
