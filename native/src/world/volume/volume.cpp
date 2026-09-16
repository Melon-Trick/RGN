#include <algorithm>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/world/clearance/volume_clearance_field.h>
#include <beyond_the_stars/world/geometry/voxel_grid_geometry.h>
#include <beyond_the_stars/world/occupancy/deferred_occlusion_removal.h>
#include <beyond_the_stars/world/persistence/volume_archive_codec.h>
#include <beyond_the_stars/world/query/volume_reachability.h>
#include <beyond_the_stars/world/query/volume_traversal_query.h>
#include <beyond_the_stars/world/volume/volume.h>
#include <beyond_the_stars/world/volume/volume_build_settings.h>
#include <beyond_the_stars/world/volume/volume_mutation.h>
// NOLINTNEXTLINE(misc-include-cleaner): completes the private Volume::State used below.
#include <beyond_the_stars/world/volume/volume_state.h>

#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <istream>
#include <limits>
#include <memory>
#include <memory_resource>
#include <mutex>
#include <optional>
#include <ostream>
#include <shared_mutex>
#include <span>
#include <unordered_set>
#include <utility>
#include <vector>

namespace beyond_the_stars {
namespace {
std::atomic<VolumeId> nextVolumeId{1};

template <typename Occupancy, typename BoundsOf, typename DesiredState>
void collectOccupancyChanges(const Occupancy& occupied,
                             Int3 first,
                             Int3 last,
                             const Aabb& area,
                             BoundsOf&& boundsOf,
                             DesiredState&& desiredState,
                             detail::OccupancyDelta& delta) {
    for (std::int32_t z = first.z; z <= last.z; ++z)
        for (std::int32_t y = first.y; y <= last.y; ++y)
            for (std::int32_t x = first.x; x <= last.x; ++x) {
                const Int3 coordinate{x, y, z};
                if (!boundsOf(coordinate).intersects(area))
                    continue;
                const bool desired = desiredState(coordinate);
                if (occupied.contains(coordinate) == desired)
                    continue;
                delta.staticChanges.push_back({coordinate, desired});
            }
}

} // namespace

void Volume::reserveId(VolumeId id) noexcept {
    if (id == std::numeric_limits<VolumeId>::max())
        return;
    VolumeId expected = nextVolumeId.load();
    while (expected <= id && !nextVolumeId.compare_exchange_weak(expected, id + 1U)) {}
}

Volume::Volume(Aabb volumeBounds,
               Aabb navigationBounds,
               float voxelSize,
               Int3 dimensions,
               std::uint64_t maximumPropagatedVoxelCount,
               float maximumPropagatedDistance)
    : Volume(nextVolumeId.fetch_add(1),
             volumeBounds,
             navigationBounds,
             voxelSize,
             dimensions,
             maximumPropagatedVoxelCount,
             maximumPropagatedDistance) {}

Volume::Volume(VolumeId id,
               Aabb volumeBounds,
               Aabb navigationBounds,
               float voxelSize,
               Int3 dimensions,
               std::uint64_t maximumPropagatedVoxelCount,
               float maximumPropagatedDistance)
    : id_(id), volumeBounds_(volumeBounds), navigationBounds_(navigationBounds),
      voxelSize_(voxelSize), dimensions_(dimensions),
      state_(std::make_shared<State>(volumeBounds,
                                     navigationBounds,
                                     dimensions,
                                     voxelSize,
                                     maximumPropagatedVoxelCount,
                                     maximumPropagatedDistance)),
      maximumPropagatedVoxelCount_(maximumPropagatedVoxelCount),
      maximumPropagatedDistance_(maximumPropagatedDistance) {}

Volume::Volume(VolumeId id,
               Aabb volumeBounds,
               Aabb navigationBounds,
               float voxelSize,
               Int3 dimensions,
               std::uint64_t maximumPropagatedVoxelCount,
               float maximumPropagatedDistance,
               std::shared_ptr<State> state)
    : id_(id), volumeBounds_(volumeBounds), navigationBounds_(navigationBounds),
      voxelSize_(voxelSize), dimensions_(dimensions), state_(std::move(state)),
      maximumPropagatedVoxelCount_(maximumPropagatedVoxelCount),
      maximumPropagatedDistance_(maximumPropagatedDistance) {}

Volume::~Volume() {
    // No observer remains. Release queued ownership iteratively, without rebuilding a dead
    // world or recursively destroying a potentially long chain under memory pressure.
    discardPendingRemovals();
}

void Volume::collectPendingRemovals(detail::OccupancyDelta& delta) const {
    for (const auto* node = pendingRemovals_.get(); node; node = node->next.get())
        for (const Int3 coordinate : node->voxels)
            delta.dynamicChanges.push_back({coordinate, -1});
}

void Volume::discardPendingRemovals() const noexcept {
    while (pendingRemovals_) {
        auto node = std::move(pendingRemovals_);
        pendingRemovals_ = std::move(node->next);
    }
}

void Volume::flushPendingRemovals() const {
    if (!pendingRemovals_)
        return;
    detail::OccupancyDelta delta;
    collectPendingRemovals(delta);
    static_cast<void>(detail::VolumeMutation::apply(state_, dimensions_, delta));
    discardPendingRemovals();
}

std::shared_lock<std::shared_mutex> Volume::readLock() const {
    std::shared_lock lock(mutex_);
    // Upgrade by releasing/reacquiring, then recheck under the read lock: another owner may
    // have queued a release in between. No mutable generation escapes a failed flush.
    while (pendingRemovals_) {
        lock.unlock();
        {
            std::unique_lock write(mutex_);
            flushPendingRemovals();
        }
        lock.lock();
    }
    return lock;
}

std::unique_lock<std::shared_mutex> Volume::writeLock() const {
    std::unique_lock lock(mutex_);
    flushPendingRemovals();
    return lock;
}

bool Volume::contains(Int3 coordinate) const noexcept {
    return detail::gridContains(dimensions_, coordinate);
}

std::optional<Int3> Volume::worldToVoxel(Vec3 point) const noexcept {
    return detail::gridWorldToVoxel(navigationBounds_, voxelSize_, dimensions_, point);
}

Vec3 Volume::voxelCenter(Int3 coordinate) const noexcept {
    return detail::gridVoxelCenter(navigationBounds_.min, voxelSize_, coordinate);
}
Aabb Volume::voxelBounds(Int3 coordinate) const noexcept {
    return detail::gridVoxelBounds(navigationBounds_.min, voxelSize_, coordinate);
}

bool Volume::occupied(Int3 coordinate) const {
    if (!contains(coordinate))
        return true;
    auto lock = readLock();
    return occupiedLocked(coordinate);
}

bool Volume::occupiedLocked(Int3 coordinate) const {
    return state_->occupancyView().occupied(coordinate);
}

bool Volume::traversable(Int3 coordinate, float radius) const {
    auto lock = readLock();
    const detail::VolumeTraversalQuery query{volumeBounds_,
                                             navigationBounds_,
                                             dimensions_,
                                             voxelSize_,
                                             state_->occupancyView(),
                                             state_->clearanceField};
    return query.traversable(coordinate, radius);
}

float Volume::clearance(Int3 coordinate, float maximumDistance) const {
    if (!contains(coordinate) || !std::isfinite(maximumDistance) || maximumDistance <= 0.0F)
        return 0.0F;

    auto lock = readLock();
    return state_->clearanceField.clearance(coordinate, maximumDistance, state_->occupancyView());
}

float Volume::clearanceAt(Vec3 position, float maximumDistance) const {
    if (!position.finite() || !std::isfinite(maximumDistance) || maximumDistance <= 0.0F
        || !navigationBounds_.contains(position))
        return 0.0F;
    const auto coordinate = worldToVoxel(position);
    if (!coordinate)
        return 0.0F;
    auto lock = readLock();
    return state_->clearanceField.clearanceAt(
        position, *coordinate, maximumDistance, state_->occupancyView());
}

Vec3 Volume::clearanceGradient(Int3 coordinate, float maximumDistance) const {
    if (!contains(coordinate) || !std::isfinite(maximumDistance) || maximumDistance <= 0.0F)
        return {};
    auto lock = readLock();
    return state_->clearanceField.gradient(coordinate, maximumDistance, state_->occupancyView());
}

ClearanceFieldStats Volume::clearanceFieldStats() const {
    auto lock = readLock();
    return state_->clearanceField.stats();
}

void Volume::clearClearanceFieldCache() const {
    auto lock = readLock();
    state_->clearanceField.clear();
}

std::span<const Int3> Volume::freeNeighbours(Int3 coordinate,
                                             std::span<Int3, 26> storage,
                                             int connectivity,
                                             float radius) const {
    auto lock = readLock();
    const detail::VolumeTraversalQuery query{volumeBounds_,
                                             navigationBounds_,
                                             dimensions_,
                                             voxelSize_,
                                             state_->occupancyView(),
                                             state_->clearanceField};
    return query.freeNeighbours(coordinate, storage, connectivity, radius);
}

std::optional<Int3> Volume::closestFree(Vec3 point,
                                        float radius,
                                        std::size_t maximumVisited,
                                        std::pmr::memory_resource* scratch) const {
    // Retaining State triggers COW for concurrent writers without allocating a Volume wrapper.
    // In particular, a scratch-budget reclaimer may call back into this Volume safely.
    std::shared_ptr<State> snapshot;
    {
        auto lock = readLock();
        snapshot = state_;
    }
    const detail::VolumeTraversalQuery query{volumeBounds_,
                                             navigationBounds_,
                                             dimensions_,
                                             voxelSize_,
                                             snapshot->occupancyView(),
                                             snapshot->clearanceField};
    return query.closestFree(point, radius, maximumVisited, scratch);
}

std::vector<Int3> Volume::occupiedVoxels() const {
    return occupiedVoxels(std::numeric_limits<std::size_t>::max());
}

std::vector<Int3> Volume::occupiedVoxels(std::size_t maximumCount) const {
    auto lock = readLock();
    const auto occupancy = state_->occupancyView();
    std::vector<Int3> result;
    result.reserve(std::min(occupancy.size(), maximumCount));
    occupancy.forEachOccupied([&](Int3 coordinate) {
        if (result.size() < maximumCount)
            result.push_back(coordinate);
    });
    return result;
}

std::uint64_t Volume::leafMask(Int3 leafCoordinate) const {
    auto lock = readLock();
    return state_->hierarchy.leafMask(leafCoordinate);
}

std::size_t Volume::hierarchyLayerCount() const {
    auto lock = readLock();
    return state_->hierarchy.layerCount();
}

std::uint8_t Volume::occupiedChildrenMask(LayerIndex layer, SpatialCode parentCode) const {
    auto lock = readLock();
    return state_->hierarchy.occupiedChildrenMask(layer, parentCode);
}

std::uint8_t Volume::fullyOccupiedChildrenMask(LayerIndex layer, SpatialCode parentCode) const {
    auto lock = readLock();
    return state_->hierarchy.fullyOccupiedChildrenMask(layer, parentCode);
}

std::vector<HierarchyLayerStats> Volume::hierarchyStats() const {
    auto lock = readLock();
    return state_->hierarchy.stats();
}

bool Volume::setOccupied(Int3 coordinate, bool value) {
    if (!contains(coordinate))
        return false;
    auto lock = writeLock();
    if (state_->occupied.contains(coordinate) == value)
        return false;
    detail::OccupancyDelta delta;
    delta.staticChanges.push_back({coordinate, value});
    return detail::VolumeMutation::apply(state_, dimensions_, delta) != 0;
}

std::size_t Volume::setOccupied(const Aabb& area, bool value) {
    if (!area.valid() || !area.intersects(navigationBounds_))
        return 0;
    const auto first = worldToVoxel(navigationBounds_.closestPoint(area.min));
    const auto last = worldToVoxel(navigationBounds_.closestPoint(area.max));
    if (!first || !last)
        return 0;
    auto lock = writeLock();
    detail::OccupancyDelta delta;
    collectOccupancyChanges(
        state_->occupied,
        *first,
        *last,
        area,
        [this](Int3 coordinate) { return voxelBounds(coordinate); },
        [value](Int3) { return value; },
        delta);
    return detail::VolumeMutation::apply(state_, dimensions_, delta);
}

std::size_t Volume::replaceOccupied(const Aabb& area, std::span<const Int3> occupiedCoordinates) {
    if (!area.valid() || !area.intersects(navigationBounds_))
        return 0;
    std::unordered_set<Int3, Int3Hash> replacement;
    replacement.reserve(occupiedCoordinates.size());
    for (const Int3 coordinate : occupiedCoordinates) {
        if (!contains(coordinate) || !area.intersects(voxelBounds(coordinate))
            || !replacement.insert(coordinate).second)
            return 0;
    }
    const auto first = worldToVoxel(navigationBounds_.closestPoint(area.min));
    const auto last = worldToVoxel(navigationBounds_.closestPoint(area.max));
    if (!first || !last)
        return 0;

    auto lock = writeLock();
    detail::OccupancyDelta delta;
    collectOccupancyChanges(
        state_->occupied,
        *first,
        *last,
        area,
        [this](Int3 coordinate) { return voxelBounds(coordinate); },
        [&replacement](Int3 coordinate) { return replacement.contains(coordinate); },
        delta);
    return detail::VolumeMutation::apply(state_, dimensions_, delta);
}

ReachabilityPruneResult Volume::retainReachableFrom(std::span<const Vec3> seeds,
                                                    float agentRadius,
                                                    std::size_t maximumVisitedVoxels) {
    auto lock = writeLock();
    const detail::VolumeTraversalQuery query{volumeBounds_,
                                             navigationBounds_,
                                             dimensions_,
                                             voxelSize_,
                                             state_->occupancyView(),
                                             state_->clearanceField};
    auto analysis =
        detail::VolumeReachability::analyze(seeds, agentRadius, maximumVisitedVoxels, query);
    ReachabilityPruneResult result{
        analysis.status, analysis.reachableVoxelCount, analysis.prunedCoordinates.size()};
    if (analysis.status != ReachabilityPruneStatus::success)
        return result;

    detail::OccupancyDelta delta;
    delta.staticChanges.reserve(analysis.prunedCoordinates.size());
    for (const Int3 coordinate : analysis.prunedCoordinates)
        delta.staticChanges.push_back({coordinate, true});
    if (result.prunedVoxelCount > 0) {
        delta.rebuildDerivedState = true;
        static_cast<void>(detail::VolumeMutation::apply(state_, dimensions_, delta));
    }
    return result;
}

SvoStats Volume::stats() const {
    auto lock = readLock();
    const std::size_t occupiedCount = state_->occupancyView().size();
    return {dimensions_,
            static_cast<std::uint64_t>(dimensions_.x) * static_cast<std::uint64_t>(dimensions_.y)
                * static_cast<std::uint64_t>(dimensions_.z),
            occupiedCount,
            state_->hierarchy.leafCount(),
            state_->hierarchy.occupiedNodesPerLayer(),
            state_->revision,
            state_->fullHierarchyRebuildCount,
            state_->incrementalHierarchyUpdateCount,
            state_->lastIncrementalHierarchyNodesTouched};
}

std::uint64_t Volume::revision() const {
    auto lock = readLock();
    return state_->revision;
}

std::shared_ptr<const Volume> Volume::immutableSnapshot() const {
    auto lock = readLock();
    auto result = std::shared_ptr<Volume>(new Volume(id_,
                                                     volumeBounds_,
                                                     navigationBounds_,
                                                     voxelSize_,
                                                     dimensions_,
                                                     maximumPropagatedVoxelCount_,
                                                     maximumPropagatedDistance_,
                                                     state_));
    return result;
}

bool Volume::serialize(std::ostream& output) const {
    return detail::VolumeArchiveCodec::write(*this, output);
}

BuildResult Volume::deserialize(std::istream& input, const VolumeArchiveLimits& limits) {
    return detail::VolumeArchiveCodec::read(input, limits);
}

} // namespace beyond_the_stars
