#pragma once

#include <BeyondTheStars/Navigation/NavigationTypes.h>
#include <BeyondTheStars/Navigation/NavigationSettings.h>
#include <BeyondTheStars/Navigation/NavigationUtils.h>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <memory>
#include <optional>
#include <shared_mutex>
#include <span>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace beyond_the_stars {

namespace detail {
class VolumeArchiveCodec;
class VolumeClearanceField;
}

enum class BuildError {
    none,
    invalidBounds,
    invalidVoxelSize,
    gridTooLarge,
    coordinateOverflow,
    invalidData,
    ioFailure,
};

struct SvoStats {
    Int3 dimensions{};
    std::uint64_t voxelCount{};
    std::size_t occupiedVoxelCount{};
    std::size_t leafCount{};
    std::vector<std::size_t> occupiedNodesPerLayer;
    std::uint64_t revision{};
    std::uint64_t fullHierarchyRebuildCount{};
    std::uint64_t incrementalHierarchyUpdateCount{};
    std::size_t lastIncrementalHierarchyNodesTouched{};
};

struct HierarchyLayerStats {
    LayerIndex layer{};
    std::uint32_t voxelScale{1};
    std::size_t occupiedNodeCount{};
    std::size_t fullyOccupiedNodeCount{};
};

enum class ReachabilityPruneStatus {
    success,
    invalidRequest,
    noValidSeed,
    budgetExceeded,
};

struct ReachabilityPruneResult {
    ReachabilityPruneStatus status{ReachabilityPruneStatus::invalidRequest};
    std::size_t reachableVoxelCount{};
    std::size_t prunedVoxelCount{};

    [[nodiscard]] explicit operator bool() const noexcept {
        return status == ReachabilityPruneStatus::success;
    }
};

struct ClearanceFieldStats {
    std::size_t cachedTileCount{};
    std::size_t cachedSampleCount{};
    std::uint64_t queryCount{};
    std::uint64_t hitCount{};
    std::uint64_t missCount{};
    std::uint64_t invalidationCount{};
    std::uint64_t invalidatedTileCount{};
    std::size_t propagatedVoxelCount{};
    std::uint64_t propagationUpdateCount{};
    std::uint64_t propagationWorkItemCount{};
    bool incrementalPropagationEnabled{};
};

class GeometryProvider;
class NavigationDynamicOcclusion;
class Volume;

struct BuildResult {
    std::shared_ptr<Volume> volume;
    BuildError error{BuildError::none};
    std::string message;
    [[nodiscard]] explicit operator bool() const noexcept { return volume != nullptr && error == BuildError::none; }
};

class Volume final {
public:
    static BuildResult build(Aabb volumeBounds, const GeometryProvider& geometry,
                             BuildSettings settings = {});
    static BuildResult empty(Aabb volumeBounds, BuildSettings settings = {});

    Volume(const Volume&) = delete;
    Volume& operator=(const Volume&) = delete;
    ~Volume();

    [[nodiscard]] VolumeId id() const noexcept { return id_; }
    [[nodiscard]] const Aabb& volumeBounds() const noexcept { return volumeBounds_; }
    [[nodiscard]] const Aabb& navigationBounds() const noexcept { return navigationBounds_; }
    [[nodiscard]] float voxelSize() const noexcept { return voxelSize_; }
    [[nodiscard]] Int3 dimensions() const noexcept { return dimensions_; }
    [[nodiscard]] std::uint64_t revision() const noexcept { return revision_.load(); }
    [[nodiscard]] SvoStats stats() const;
    [[nodiscard]] bool serialize(std::ostream& output) const;
    static BuildResult deserialize(std::istream& input, const SerializationLimits& limits = {});

    [[nodiscard]] bool contains(Int3 coordinate) const noexcept;
    [[nodiscard]] bool contains(Vec3 point) const noexcept { return volumeBounds_.contains(point); }
    [[nodiscard]] std::optional<Int3> worldToVoxel(Vec3 point) const noexcept;
    [[nodiscard]] Vec3 voxelCenter(Int3 coordinate) const noexcept;
    [[nodiscard]] Aabb voxelBounds(Int3 coordinate) const noexcept;
    [[nodiscard]] bool occupied(Int3 coordinate) const;
    [[nodiscard]] bool traversable(Int3 coordinate, float radius = 0.0F) const;
    [[nodiscard]] float clearance(
        Int3 coordinate, float maximumDistance) const;
    [[nodiscard]] float clearanceAt(
        Vec3 position, float maximumDistance) const;
    [[nodiscard]] Vec3 clearanceGradient(
        Int3 coordinate, float maximumDistance) const;
    [[nodiscard]] ClearanceFieldStats clearanceFieldStats() const;
    void clearClearanceFieldCache() const;
    [[nodiscard]] std::vector<Int3> freeNeighbours(Int3 coordinate, int connectivity = 26,
                                                   float radius = 0.0F) const;
    [[nodiscard]] std::optional<Int3> closestFree(Vec3 point, float radius = 0.0F,
                                                  std::size_t maximumVisited = 100'000) const;
    [[nodiscard]] std::vector<Int3> occupiedVoxels() const;
    [[nodiscard]] std::uint64_t leafMask(Int3 leafCoordinate) const;
    [[nodiscard]] std::size_t hierarchyLayerCount() const;
    [[nodiscard]] std::uint8_t occupiedChildrenMask(
        LayerIndex layer, SpatialCode parentCode) const;
    [[nodiscard]] std::uint8_t fullyOccupiedChildrenMask(
        LayerIndex layer, SpatialCode parentCode) const;
    [[nodiscard]] std::vector<HierarchyLayerStats> hierarchyStats() const;
    [[nodiscard]] std::shared_ptr<const Volume> immutableSnapshot() const;

    bool setOccupied(Int3 coordinate, bool value);
    std::size_t setOccupied(const Aabb& area, bool value);
    std::size_t replaceOccupied(
        const Aabb& area, std::span<const Int3> occupiedCoordinates);
    [[nodiscard]] ReachabilityPruneResult retainReachableFrom(
        std::span<const Vec3> seeds, float agentRadius = 0.0F,
        std::size_t maximumVisitedVoxels = 10'000'000);

private:
    friend class NavigationDynamicOcclusion;
    friend class detail::VolumeArchiveCodec;
    struct OccupancyDelta;
    struct Storage;
    Volume(Aabb volumeBounds, Aabb navigationBounds, float voxelSize,
           Int3 dimensions, std::uint64_t maximumPropagatedVoxelCount,
           float maximumPropagatedDistance);
    Volume(VolumeId id, Aabb volumeBounds, Aabb navigationBounds,
           float voxelSize, Int3 dimensions,
           std::uint64_t maximumPropagatedVoxelCount,
           float maximumPropagatedDistance);
    Volume(VolumeId id, Aabb volumeBounds, Aabb navigationBounds,
           float voxelSize, Int3 dimensions,
           std::uint64_t maximumPropagatedVoxelCount,
           float maximumPropagatedDistance,
           std::shared_ptr<Storage> storage,
           std::shared_ptr<detail::VolumeClearanceField> clearanceField);
    static BuildResult create(Aabb volumeBounds, BuildSettings settings);
    static void reserveId(VolumeId id) noexcept;
    void detachForWriteLocked();
    [[nodiscard]] std::size_t applyOccupancyDeltaLocked(
        OccupancyDelta delta);
    void rebuildHierarchyLocked();
    void updateHierarchyLocked(std::span<const Int3> changedCoordinates);
    [[nodiscard]] bool occupiedLocked(Int3 coordinate) const;
    [[nodiscard]] float clearanceLocked(
        Int3 coordinate, float maximumDistance) const;
    [[nodiscard]] bool traversableLocked(Int3 coordinate, float radius) const;
    void invalidateClearanceFieldLocked(Int3 minimum, Int3 maximum);
    void updateClearanceFieldLocked(
        const std::vector<std::pair<Int3, bool>>& changes);
    void rebuildClearanceFieldLocked();
    [[nodiscard]] bool replaceDynamicOcclusion(
        const std::unordered_set<Int3, Int3Hash>& previous,
        const std::unordered_set<Int3, Int3Hash>& replacement);

    VolumeId id_{};
    Aabb volumeBounds_{};
    Aabb navigationBounds_{};
    float voxelSize_{};
    Int3 dimensions_{};
    mutable std::shared_mutex mutex_;
    std::shared_ptr<Storage> storage_;
    mutable std::shared_ptr<detail::VolumeClearanceField> clearanceField_;
    std::uint64_t maximumPropagatedVoxelCount_{};
    float maximumPropagatedDistance_{};
    std::atomic<std::uint64_t> revision_{1};
    std::atomic<std::uint64_t> fullHierarchyRebuildCount_{};
    std::atomic<std::uint64_t> incrementalHierarchyUpdateCount_{};
    std::atomic<std::size_t> lastIncrementalHierarchyNodesTouched_{};
};

} // namespace beyond_the_stars
