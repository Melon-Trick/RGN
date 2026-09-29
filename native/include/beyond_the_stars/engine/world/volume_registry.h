#pragma once

#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/world/raycasting/navigation_multi_chunk_raycaster.h>

#include <cstdint>
#include <memory>
#include <span>
#include <vector>

namespace beyond_the_stars {

class NavigationSnapshot;
class Volume;

/// Atomic publication point for the mutable application navigation world.
///
/// Mutations construct a new immutable snapshot generation. Readers never observe a partially
/// updated set of volumes or portals and can retain older generations safely.
/// Removed volume owners are released after publication and outside the writer lock.
/// Their deleters may reenter ordinary registry operations; they must not reenter
/// a registry whose own lifetime is ending. Reentrant writes create later generations.
class VolumeRegistry final {
public:
    /// Constructs an empty registry at its initial generation.
    VolumeRegistry();
    ~VolumeRegistry();
    VolumeRegistry(const VolumeRegistry&) = delete;
    VolumeRegistry& operator=(const VolumeRegistry&) = delete;
    VolumeRegistry(VolumeRegistry&&) noexcept;
    VolumeRegistry& operator=(VolumeRegistry&&) noexcept;

    [[nodiscard]] bool registerVolume(std::shared_ptr<Volume> volume);
    [[nodiscard]] bool registerVolumes(std::span<const std::shared_ptr<Volume>> volumes);
    [[nodiscard]] bool publishWorld(std::span<const std::shared_ptr<Volume>> volumes,
                                    std::span<const NavigationPortal> portals);
    [[nodiscard]] bool unregisterVolume(VolumeId id);
    [[nodiscard]] bool unregisterVolumes(std::span<const VolumeId> ids);
    void clear();

    [[nodiscard]] std::shared_ptr<Volume> volume(VolumeId id) const;
    [[nodiscard]] std::shared_ptr<Volume> volumeAt(Vec3 position) const;
    [[nodiscard]] std::vector<VolumeId> volumeIds() const;
    [[nodiscard]] std::shared_ptr<const NavigationSnapshot> captureSnapshot() const;
    [[nodiscard]] std::uint64_t generation() const noexcept;

    [[nodiscard]] PathResult findPath(Vec3 start,
                                      Vec3 goal,
                                      const QueryOptions& options = {},
                                      float maximumInterVolumeGap = 0.0F) const;
    [[nodiscard]] MultiChunkRaycastHit
    raycast(Vec3 start, Vec3 end, float radius = 0.0F, bool collectTraversal = false) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace beyond_the_stars
