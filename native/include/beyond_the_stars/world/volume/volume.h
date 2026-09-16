#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/world/volume/volume_build_settings.h>

#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <memory>
#include <memory_resource>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <span>
#include <string>
#include <vector>

namespace beyond_the_stars {

namespace detail {
class VolumeArchiveCodec;
class VolumeMutation;
struct DeferredOcclusionRemoval;
struct OccupancyDelta;
} // namespace detail

/// Machine-readable volume construction/archive failure.
enum class BuildError {
    /// No failure.
    none,
    /// Bounds are non-finite, inverted or empty.
    invalidBounds,
    /// Voxel resolution/padding/distance settings are invalid.
    invalidVoxelSize,
    /// Requested grid exceeds configured voxel/allocation budgets.
    gridTooLarge,
    /// Coordinate or Morton-code representation would overflow.
    coordinateOverflow,
    /// Geometry/archive contents violate structural invariants.
    invalidData,
    /// Stream read/write failed.
    ioFailure,
};

/// Snapshot of sparse-volume occupancy/hierarchy work and revision counters.
struct SvoStats {
    /// Grid dimensions and total addressable voxel count.
    Int3 dimensions{};
    std::uint64_t voxelCount{};
    /// Occupied fine voxels and allocated leaf masks.
    std::size_t occupiedVoxelCount{};
    std::size_t leafCount{};
    /// Occupied hierarchy-node count from fine to coarse layer.
    std::vector<std::size_t> occupiedNodesPerLayer;
    /// Monotonic content revision.
    std::uint64_t revision{};
    /// Lifetime full and incremental hierarchy update counters.
    std::uint64_t fullHierarchyRebuildCount{};
    std::uint64_t incrementalHierarchyUpdateCount{};
    /// Hierarchy nodes visited/touched by the most recent incremental update.
    std::size_t lastIncrementalHierarchyNodesTouched{};
};

/// Occupancy summary for one sparse hierarchy layer.
struct HierarchyLayerStats {
    /// Layer index and voxel edge scale relative to the fine grid.
    LayerIndex layer{};
    std::uint32_t voxelScale{1};
    /// Partially/fully occupied node counts.
    std::size_t occupiedNodeCount{};
    std::size_t fullyOccupiedNodeCount{};
};

/// Terminal status of seed-based reachability pruning.
enum class ReachabilityPruneStatus {
    /// Pruning completed within budget.
    success,
    /// Radius, seeds or budget were invalid.
    invalidRequest,
    /// No seed could be projected onto traversable space.
    noValidSeed,
    /// maximumVisitedVoxels was exhausted before traversal completed.
    budgetExceeded,
};

/// Reachability-pruning outcome and voxel counts.
struct ReachabilityPruneResult {
    /// Machine-readable status.
    ReachabilityPruneStatus status{ReachabilityPruneStatus::invalidRequest};
    /// Traversable voxels retained and unreachable occupied/traversable voxels removed.
    std::size_t reachableVoxelCount{};
    std::size_t prunedVoxelCount{};

    /// Returns true only for a complete successful prune.
    [[nodiscard]] explicit operator bool() const noexcept {
        return status == ReachabilityPruneStatus::success;
    }
};

/// Cache, query, invalidation and propagation telemetry for the distance field.
struct ClearanceFieldStats {
    /// Currently cached tiles and scalar samples.
    std::size_t cachedTileCount{};
    std::size_t cachedSampleCount{};
    /// Lifetime query/hit/miss counters.
    std::uint64_t queryCount{};
    std::uint64_t hitCount{};
    std::uint64_t missCount{};
    /// Lifetime invalidation count and total invalidated tiles.
    std::uint64_t invalidationCount{};
    std::uint64_t invalidatedTileCount{};
    /// Number of voxels represented by the eagerly propagated field.
    std::size_t propagatedVoxelCount{};
    /// Lifetime propagation updates and processed work items.
    std::uint64_t propagationUpdateCount{};
    std::uint64_t propagationWorkItemCount{};
    /// Whether local occupancy edits use incremental propagation instead of full rebuilds.
    bool incrementalPropagationEnabled{};
};

class GeometryProvider;
class NavigationDynamicOcclusion;
class Volume;

/// Owned volume or descriptive construction/deserialization failure.
struct BuildResult {
    /// Constructed volume on success.
    std::shared_ptr<Volume> volume;
    /// Machine-readable failure category.
    BuildError error{BuildError::none};
    /// Human-readable diagnostic; not a stable machine category.
    std::string message;
    /// Returns true when a volume exists and no error was recorded.
    [[nodiscard]] explicit operator bool() const noexcept {
        return volume != nullptr && error == BuildError::none;
    }
};

/// Sparse, mutable voxel navigation volume with incremental hierarchy and clearance data.
///
/// Volume owns its navigation state behind a reader/writer lock. Const queries may run
/// concurrently; occupancy mutation is serialized internally and advances revision().
/// immutableSnapshot() creates a revision-stable shared-state view for asynchronous work.
/// Coordinates passed as Int3 are local voxel indices; Vec3 values are in the host world frame
/// defined by volumeBounds().
///
/// @par Strategy and memory invariant
/// Occupancy and hierarchy materialize sparse pages/masks only for represented space. Mutations
/// repair affected ancestors and invalidate local clearance data instead of rebuilding the complete
/// volume. Memory must scale with materialized nodes, not the enclosing dense voxel count.
///
/// @par Publication and replacement
/// Readers retain immutable shared state while a mutation prepares a new revision. No query
/// observes partially updated occupancy/hierarchy. A failed occupancy mutation preserves the
/// previous revision and can be retried, even when no snapshot exists. Full-build storage may be
/// replaced by a Morton/radix layout only after archive, query, incremental-update and
/// bytes-per-active-node oracles remain green.
/// Failed automatic obstacle releases remain owned by this Volume. The next state read or write
/// retries their atomic removal before accessing live data; allocation failure propagates instead
/// of reporting obsolete occupancy as current. Previously acquired snapshots are unaffected.
class Volume final {
public:
    /// Voxelizes triangles from @p geometry inside @p volumeBounds.
    /// @return A volume or BuildError with a human-readable message; never throws for bad input.
    static BuildResult
    build(Aabb volumeBounds, const GeometryProvider& geometry, VolumeBuildSettings settings = {});
    /// Constructs a completely traversable volume without geometry enumeration.
    static BuildResult empty(Aabb volumeBounds, VolumeBuildSettings settings = {});

    /// Volumes are identity-bearing and intentionally non-copyable.
    Volume(const Volume&) = delete;
    /// Volumes are identity-bearing and intentionally non-assignable.
    Volume& operator=(const Volume&) = delete;
    /// Volumes retain stable identity and lock ownership, so moves are forbidden.
    Volume(Volume&&) = delete;
    Volume& operator=(Volume&&) = delete;
    /// Releases shared state after outstanding snapshots/readers release their references.
    ~Volume();

    /// Returns the stable process/archive identity of this volume.
    [[nodiscard]] VolumeId id() const noexcept {
        return id_;
    }
    /// Returns requested source bounds before grid alignment/padding.
    [[nodiscard]] const Aabb& volumeBounds() const noexcept {
        return volumeBounds_;
    }
    /// Returns actual voxel-aligned navigable bounds.
    [[nodiscard]] const Aabb& navigationBounds() const noexcept {
        return navigationBounds_;
    }
    /// Returns cubic voxel edge length in world units.
    [[nodiscard]] float voxelSize() const noexcept {
        return voxelSize_;
    }
    /// Returns fine-grid voxel counts along each axis.
    [[nodiscard]] Int3 dimensions() const noexcept {
        return dimensions_;
    }
    /// Returns the monotonic occupancy/navigation revision under a shared lock.
    [[nodiscard]] std::uint64_t revision() const;
    /// Captures occupancy, hierarchy and incremental-update diagnostics.
    [[nodiscard]] SvoStats stats() const;
    /// Writes a versioned checksummed archive to @p output.
    /// @return false on stream failure or inconsistent state.
    [[nodiscard]] bool serialize(std::ostream& output) const;
    /// Reads and validates a versioned archive subject to defensive @p limits.
    static BuildResult deserialize(std::istream& input, const VolumeArchiveLimits& limits = {});

    /// Tests whether @p coordinate lies inside the local voxel grid.
    [[nodiscard]] bool contains(Int3 coordinate) const noexcept;
    /// Tests whether @p point lies inside requested source bounds.
    [[nodiscard]] bool contains(Vec3 point) const noexcept {
        return volumeBounds_.contains(point);
    }
    /// Converts a contained world point to local voxel coordinates.
    /// @return nullopt for non-finite/out-of-bounds points.
    [[nodiscard]] std::optional<Int3> worldToVoxel(Vec3 point) const noexcept;
    /// Returns the world-space center of @p coordinate.
    /// @pre contains(coordinate).
    [[nodiscard]] Vec3 voxelCenter(Int3 coordinate) const noexcept;
    /// Returns world-space bounds of @p coordinate.
    /// @pre contains(coordinate).
    [[nodiscard]] Aabb voxelBounds(Int3 coordinate) const noexcept;
    /// Returns whether a contained coordinate is occupied; out-of-range coordinates are blocked.
    [[nodiscard]] bool occupied(Int3 coordinate) const;
    /// Tests hard spherical clearance around a coordinate.
    /// @param coordinate Local voxel coordinate to test.
    /// @param radius Required non-negative clearance in world units.
    [[nodiscard]] bool traversable(Int3 coordinate, float radius = 0.0F) const;
    /// Returns nearest-obstacle distance, clamped by @p maximumDistance.
    [[nodiscard]] float clearance(Int3 coordinate, float maximumDistance) const;
    /// Samples nearest-obstacle distance at a world position.
    [[nodiscard]] float clearanceAt(Vec3 position, float maximumDistance) const;
    /// Estimates direction of increasing clearance at a voxel.
    [[nodiscard]] Vec3 clearanceGradient(Int3 coordinate, float maximumDistance) const;
    /// Captures distance-field cache/propagation telemetry.
    [[nodiscard]] ClearanceFieldStats clearanceFieldStats() const;
    /// Invalidates lazily cached clearance tiles without changing occupancy/revision.
    void clearClearanceFieldCache() const;
    /// Writes traversable neighbours in z/y/x order under 6, 18 or 26 connectivity and hard radius.
    /// A 3x3x3 voxel neighbourhood contains at most 26 neighbours, excluding its center.
    /// Returns a view into caller-owned storage, valid until that storage is changed/destroyed.
    /// Result collection allocates nothing; positive-radius clearance cache misses may allocate.
    [[nodiscard]] std::span<const Int3> freeNeighbours(Int3 coordinate,
                                                       std::span<Int3, 26> storage,
                                                       int connectivity = 26,
                                                       float radius = 0.0F) const;
    /// Finds the closest traversable voxel using a bounded local search.
    /// Retains one copy-on-write generation; allocator callbacks execute without the Volume lock.
    /// Optional scratch storage is borrowed for this call only; null uses the default PMR resource.
    /// Allocation failures propagate, rather than being reported as an unreachable point.
    /// Clearance-cache allocations are independent of this scratch resource.
    /// @return nullopt when projection fails or maximumVisited is exhausted.
    [[nodiscard]] std::optional<Int3>
    closestFree(Vec3 point,
                float radius = 0.0F,
                std::size_t maximumVisited = static_cast<std::size_t>(
                    configuration::defaults::volume::query::maximumVisitedVoxels),
                std::pmr::memory_resource* scratch = nullptr) const;
    /// Returns all occupied fine voxels in deterministic spatial order.
    [[nodiscard]] std::vector<Int3> occupiedVoxels() const;
    /// Deterministic prefix, with output storage bounded by @p maximumCount.
    [[nodiscard]] std::vector<Int3> occupiedVoxels(std::size_t maximumCount) const;
    /// Returns the 64-bit subvoxel occupancy mask for a local leaf coordinate.
    [[nodiscard]] std::uint64_t leafMask(Int3 leafCoordinate) const;
    /// Returns number of materialized sparse hierarchy layers.
    [[nodiscard]] std::size_t hierarchyLayerCount() const;
    /// Returns occupied child bits for one parent, or zero when it is absent/invalid.
    [[nodiscard]] std::uint8_t occupiedChildrenMask(LayerIndex layer, SpatialCode parentCode) const;
    /// Returns fully occupied child bits for one parent.
    [[nodiscard]] std::uint8_t fullyOccupiedChildrenMask(LayerIndex layer,
                                                         SpatialCode parentCode) const;
    /// Captures per-layer occupancy summaries.
    [[nodiscard]] std::vector<HierarchyLayerStats> hierarchyStats() const;
    /// Creates a logically immutable view sharing revision-stable state.
    ///
    /// Later mutations use copy-on-write and do not alter the returned snapshot.
    [[nodiscard]] std::shared_ptr<const Volume> immutableSnapshot() const;

    /// Changes one voxel and incrementally repairs affected hierarchy/clearance ancestors.
    /// @return true when occupancy changed; false for invalid coordinates or an identical value.
    bool setOccupied(Int3 coordinate, bool value);
    /// Changes every voxel intersecting @p area.
    /// @return number of voxels whose occupancy changed.
    std::size_t setOccupied(const Aabb& area, bool value);
    /// Atomically replaces occupancy within @p area from local coordinates.
    /// @return number of changed voxels.
    std::size_t replaceOccupied(const Aabb& area, std::span<const Int3> occupiedCoordinates);
    /// Removes traversable components not reachable from any projected seed.
    /// @param seeds World-space positions projected onto traversable voxels.
    /// @param agentRadius Required non-negative clearance for the flood fill.
    /// @param maximumVisitedVoxels Hard flood-fill budget; exhaustion leaves a failure status.
    [[nodiscard]] ReachabilityPruneResult
    retainReachableFrom(std::span<const Vec3> seeds,
                        float agentRadius = 0.0F,
                        std::size_t maximumVisitedVoxels = static_cast<std::size_t>(
                            configuration::defaults::volume::query::maximumEnumeratedVoxels));

private:
    friend class NavigationDynamicOcclusion;
    friend class detail::VolumeArchiveCodec;
    friend class detail::VolumeMutation;
    struct State;
    Volume(Aabb volumeBounds,
           Aabb navigationBounds,
           float voxelSize,
           Int3 dimensions,
           std::uint64_t maximumPropagatedVoxelCount,
           float maximumPropagatedDistance);
    Volume(VolumeId id,
           Aabb volumeBounds,
           Aabb navigationBounds,
           float voxelSize,
           Int3 dimensions,
           std::uint64_t maximumPropagatedVoxelCount,
           float maximumPropagatedDistance);
    Volume(VolumeId id,
           Aabb volumeBounds,
           Aabb navigationBounds,
           float voxelSize,
           Int3 dimensions,
           std::uint64_t maximumPropagatedVoxelCount,
           float maximumPropagatedDistance,
           std::shared_ptr<State> state);
    static BuildResult create(Aabb volumeBounds, VolumeBuildSettings settings);
    static void reserveId(VolumeId id) noexcept;
    [[nodiscard]] bool occupiedLocked(Int3 coordinate) const;
    [[nodiscard]] std::shared_lock<std::shared_mutex> readLock() const;
    [[nodiscard]] std::unique_lock<std::shared_mutex> writeLock() const;
    void collectPendingRemovals(detail::OccupancyDelta& delta) const;
    void discardPendingRemovals() const noexcept;
    void flushPendingRemovals() const;

    VolumeId id_{};
    Aabb volumeBounds_{};
    Aabb navigationBounds_{};
    float voxelSize_{};
    Int3 dimensions_{};
    mutable std::shared_mutex mutex_;
    mutable std::shared_ptr<State> state_;
    mutable std::shared_ptr<detail::DeferredOcclusionRemoval> pendingRemovals_;
    std::uint64_t maximumPropagatedVoxelCount_{};
    float maximumPropagatedDistance_{};
};

} // namespace beyond_the_stars
