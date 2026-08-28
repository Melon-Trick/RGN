#include <BeyondTheStars/Navigation/NavigationData.h>
#include <BeyondTheStars/Navigation/ClearanceField.h>
#include <BeyondTheStars/Navigation/VolumeStorage.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstring>
#include <istream>
#include <limits>
#include <mutex>
#include <ostream>
#include <queue>

namespace beyond_the_stars {
namespace {
std::atomic<VolumeId> nextVolumeId{1};

void reserveVolumeId(VolumeId id) noexcept {
    if (id == std::numeric_limits<VolumeId>::max()) return;
    VolumeId expected = nextVolumeId.load();
    while (expected <= id &&
           !nextVolumeId.compare_exchange_weak(expected, id + 1U)) {}
}

void writeU32(std::ostream& output, std::uint32_t value) {
    const std::array<char,4> bytes{static_cast<char>(value), static_cast<char>(value >> 8U),
                                   static_cast<char>(value >> 16U), static_cast<char>(value >> 24U)};
    output.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
}
void writeU64(std::ostream& output, std::uint64_t value) {
    for (unsigned shift = 0; shift < 64; shift += 8) output.put(static_cast<char>(value >> shift));
}
void writeFloat(std::ostream& output, float value) { writeU32(output, std::bit_cast<std::uint32_t>(value)); }
bool readU32(std::istream& input, std::uint32_t& value) {
    std::array<unsigned char,4> bytes{};
    input.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    if (!input) return false;
    value = static_cast<std::uint32_t>(bytes[0]) | static_cast<std::uint32_t>(bytes[1]) << 8U |
            static_cast<std::uint32_t>(bytes[2]) << 16U | static_cast<std::uint32_t>(bytes[3]) << 24U;
    return true;
}
bool readU64(std::istream& input, std::uint64_t& value) {
    value = 0;
    for (unsigned shift = 0; shift < 64; shift += 8) {
        const int byte = input.get();
        if (byte == std::char_traits<char>::eof()) return false;
        value |= static_cast<std::uint64_t>(static_cast<unsigned char>(byte)) << shift;
    }
    return true;
}
bool readFloat(std::istream& input, float& value) {
    std::uint32_t bits{};
    if (!readU32(input, bits)) return false;
    value = std::bit_cast<float>(bits);
    return true;
}
} // namespace

Volume::Volume(Aabb volumeBounds, Aabb navigationBounds, float voxelSize,
               Int3 dimensions, std::uint64_t maximumPropagatedVoxelCount,
               float maximumPropagatedDistance)
    : Volume(nextVolumeId.fetch_add(1), volumeBounds, navigationBounds, voxelSize,
             dimensions, maximumPropagatedVoxelCount,
             maximumPropagatedDistance) {}

Volume::Volume(VolumeId id, Aabb volumeBounds, Aabb navigationBounds,
               float voxelSize, Int3 dimensions,
               std::uint64_t maximumPropagatedVoxelCount,
               float maximumPropagatedDistance)
    : id_(id), volumeBounds_(volumeBounds), navigationBounds_(navigationBounds),
      voxelSize_(voxelSize), dimensions_(dimensions),
      storage_(std::make_shared<Storage>()),
      clearanceField_(std::make_shared<ClearanceFieldCache>(
          dimensions, voxelSize, maximumPropagatedVoxelCount,
          maximumPropagatedDistance)),
      maximumPropagatedVoxelCount_(maximumPropagatedVoxelCount),
      maximumPropagatedDistance_(maximumPropagatedDistance) {}

Volume::Volume(
    VolumeId id, Aabb volumeBounds, Aabb navigationBounds, float voxelSize,
    Int3 dimensions, std::uint64_t maximumPropagatedVoxelCount,
    float maximumPropagatedDistance, std::shared_ptr<Storage> storage,
    std::shared_ptr<ClearanceFieldCache> clearanceField)
    : id_(id), volumeBounds_(volumeBounds), navigationBounds_(navigationBounds),
      voxelSize_(voxelSize), dimensions_(dimensions),
      storage_(std::move(storage)), clearanceField_(std::move(clearanceField)),
      maximumPropagatedVoxelCount_(maximumPropagatedVoxelCount),
      maximumPropagatedDistance_(maximumPropagatedDistance) {}

Volume::~Volume() = default;

void Volume::detachForWriteLocked() {
    if (!storage_.unique()) storage_ = std::make_shared<Storage>(*storage_);
    if (!clearanceField_.unique())
        clearanceField_ =
            std::make_shared<ClearanceFieldCache>(*clearanceField_);
}

std::size_t Volume::applyOccupancyDeltaLocked(OccupancyDelta delta) {
    if (delta.reportedChangeCount == 0) return 0;

    std::vector<Int3> affected;
    affected.reserve(delta.staticChanges.size() + delta.dynamicChanges.size());
    for (const auto& change : delta.staticChanges)
        affected.push_back(change.coordinate);
    for (const auto& change : delta.dynamicChanges)
        affected.push_back(change.coordinate);
    std::sort(affected.begin(), affected.end(), [](Int3 lhs, Int3 rhs) {
        if (lhs.z != rhs.z) return lhs.z < rhs.z;
        if (lhs.y != rhs.y) return lhs.y < rhs.y;
        return lhs.x < rhs.x;
    });
    affected.erase(std::unique(affected.begin(), affected.end()),
                   affected.end());

    std::vector<bool> before;
    before.reserve(affected.size());
    for (const Int3 coordinate : affected)
        before.push_back(occupiedLocked(coordinate));

    detachForWriteLocked();
    for (const auto& change : delta.staticChanges) {
        if (change.occupied)
            static_cast<void>(storage_->occupied.insert(change.coordinate));
        else
            static_cast<void>(storage_->occupied.erase(change.coordinate));
    }
    for (const auto& change : delta.dynamicChanges) {
        if (change.delta > 0)
            storage_->dynamicOcclusionCounts.increment(change.coordinate);
        else
            static_cast<void>(
                storage_->dynamicOcclusionCounts.decrement(change.coordinate));
    }

    if (delta.rebuildDerivedState) {
        rebuildHierarchyLocked();
        rebuildClearanceFieldLocked();
        revision_.fetch_add(1);
        return delta.reportedChangeCount;
    }

    std::vector<std::pair<Int3, bool>> effectiveChanges;
    effectiveChanges.reserve(affected.size());
    std::optional<Int3> addedMinimum;
    std::optional<Int3> addedMaximum;
    std::optional<Int3> removedMinimum;
    std::optional<Int3> removedMaximum;
    const auto extend = [](Int3 coordinate, std::optional<Int3>& minimum,
                           std::optional<Int3>& maximum) {
        if (!minimum) {
            minimum = coordinate;
            maximum = coordinate;
            return;
        }
        minimum->x = std::min(minimum->x, coordinate.x);
        minimum->y = std::min(minimum->y, coordinate.y);
        minimum->z = std::min(minimum->z, coordinate.z);
        maximum->x = std::max(maximum->x, coordinate.x);
        maximum->y = std::max(maximum->y, coordinate.y);
        maximum->z = std::max(maximum->z, coordinate.z);
    };
    for (std::size_t index = 0; index < affected.size(); ++index) {
        const bool after = occupiedLocked(affected[index]);
        if (before[index] == after) continue;
        effectiveChanges.emplace_back(affected[index], after);
        if (after)
            extend(affected[index], addedMinimum, addedMaximum);
        else
            extend(affected[index], removedMinimum, removedMaximum);
    }

    if (removedMinimum)
        invalidateClearanceFieldLocked(*removedMinimum, *removedMaximum);
    if (addedMinimum)
        invalidateClearanceFieldLocked(*addedMinimum, *addedMaximum);
    if (!effectiveChanges.empty()) {
        updateClearanceFieldLocked(effectiveChanges);
        std::vector<Int3> hierarchyChanges;
        hierarchyChanges.reserve(effectiveChanges.size());
        for (const auto& [coordinate, occupied] : effectiveChanges) {
            static_cast<void>(occupied);
            hierarchyChanges.push_back(coordinate);
        }
        updateHierarchyLocked(hierarchyChanges);
    }
    revision_.fetch_add(1);
    return delta.reportedChangeCount;
}

bool Volume::contains(Int3 coordinate) const noexcept {
    return coordinate.x >= 0 && coordinate.y >= 0 && coordinate.z >= 0 &&
           coordinate.x < dimensions_.x && coordinate.y < dimensions_.y && coordinate.z < dimensions_.z;
}

std::optional<Int3> Volume::worldToVoxel(Vec3 point) const noexcept {
    if (!navigationBounds_.contains(point)) return std::nullopt;
    const auto convert = [&](float value, float origin, std::int32_t maximum) {
        return std::clamp(static_cast<std::int32_t>(std::floor((value - origin) / voxelSize_)), 0, maximum - 1);
    };
    return Int3{convert(point.x, navigationBounds_.min.x, dimensions_.x),
                convert(point.y, navigationBounds_.min.y, dimensions_.y),
                convert(point.z, navigationBounds_.min.z, dimensions_.z)};
}

Vec3 Volume::voxelCenter(Int3 coordinate) const noexcept {
    return navigationBounds_.min + Vec3{(static_cast<float>(coordinate.x) + 0.5F) * voxelSize_,
                                        (static_cast<float>(coordinate.y) + 0.5F) * voxelSize_,
                                        (static_cast<float>(coordinate.z) + 0.5F) * voxelSize_};
}
Aabb Volume::voxelBounds(Int3 coordinate) const noexcept {
    const Vec3 minimum = navigationBounds_.min + Vec3{static_cast<float>(coordinate.x) * voxelSize_,
                                                       static_cast<float>(coordinate.y) * voxelSize_,
                                                       static_cast<float>(coordinate.z) * voxelSize_};
    const Vec3 delta{voxelSize_, voxelSize_, voxelSize_};
    return {minimum, minimum + delta};
}

bool Volume::occupied(Int3 coordinate) const {
    if (!contains(coordinate)) return true;
    std::shared_lock lock(mutex_);
    return occupiedLocked(coordinate);
}

bool Volume::occupiedLocked(Int3 coordinate) const {
    return storage_->occupied.contains(coordinate) ||
           storage_->dynamicOcclusionCounts.contains(coordinate);
}

float Volume::clearanceLocked(Int3 coordinate, float maximumDistance) const {
    if (const auto cached = clearanceField_->lookup(coordinate, maximumDistance))
        return *cached;

    float result{};
    if (!occupiedLocked(coordinate)) {
        const Vec3 center = voxelCenter(coordinate);
        result = std::min({maximumDistance,
                           center.x - volumeBounds_.min.x,
                           volumeBounds_.max.x - center.x,
                           center.y - volumeBounds_.min.y,
                           volumeBounds_.max.y - center.y,
                           center.z - volumeBounds_.min.z,
                           volumeBounds_.max.z - center.z});
        if (result > 0.0F) {
            if (const auto propagated =
                    clearanceField_->propagatedDistance(coordinate, result)) {
                result = std::min(result, *propagated);
            } else {
                const auto radiusInVoxels = static_cast<std::int32_t>(
                    std::ceil(result / voxelSize_)) + 1;
                for (std::int32_t z = -radiusInVoxels; z <= radiusInVoxels; ++z)
                    for (std::int32_t y = -radiusInVoxels; y <= radiusInVoxels; ++y)
                        for (std::int32_t x = -radiusInVoxels; x <= radiusInVoxels; ++x) {
                            const Int3 sample = coordinate + Int3{x, y, z};
                            if (!contains(sample) || !occupiedLocked(sample)) continue;
                            result = std::min(
                                result,
                                distance(center, voxelBounds(sample).closestPoint(center)));
                        }
            }
        }
    }
    result = std::clamp(result, 0.0F, maximumDistance);
    clearanceField_->store(coordinate, maximumDistance, result);
    return result;
}

bool Volume::traversableLocked(Int3 coordinate, float radius) const {
    if (!contains(coordinate)) return false;
    const Vec3 center = voxelCenter(coordinate);
    if (!volumeBounds_.contains(center)) return false;
    if (occupiedLocked(coordinate)) return false;
    if (radius <= 0.0F) return true;
    const float margin = std::max(voxelSize_ * 1.0e-4F,
                                  std::numeric_limits<float>::epsilon());
    return clearanceLocked(coordinate, radius + margin) > radius;
}
bool Volume::traversable(Int3 coordinate, float radius) const {
    std::shared_lock lock(mutex_);
    return traversableLocked(coordinate, std::max(0.0F, radius));
}

float Volume::clearance(Int3 coordinate, float maximumDistance) const {
    if (!contains(coordinate) || !std::isfinite(maximumDistance) ||
        maximumDistance <= 0.0F)
        return 0.0F;

    std::shared_lock lock(mutex_);
    return clearanceLocked(coordinate, maximumDistance);
}

float Volume::clearanceAt(Vec3 position, float maximumDistance) const {
    if (!position.finite() || !std::isfinite(maximumDistance) ||
        maximumDistance <= 0.0F || !navigationBounds_.contains(position))
        return 0.0F;
    const auto coordinate = worldToVoxel(position);
    if (!coordinate) return 0.0F;
    std::shared_lock lock(mutex_);
    if (occupiedLocked(*coordinate)) return 0.0F;

    float result = std::min(
        {maximumDistance,
         position.x - volumeBounds_.min.x,
         volumeBounds_.max.x - position.x,
         position.y - volumeBounds_.min.y,
         volumeBounds_.max.y - position.y,
         position.z - volumeBounds_.min.z,
         volumeBounds_.max.z - position.z});
    if (result <= 0.0F) return 0.0F;
    const auto radiusInVoxels = static_cast<std::int32_t>(
        std::ceil(result / voxelSize_)) + 1;
    for (std::int32_t z = -radiusInVoxels; z <= radiusInVoxels; ++z)
        for (std::int32_t y = -radiusInVoxels; y <= radiusInVoxels; ++y)
            for (std::int32_t x = -radiusInVoxels; x <= radiusInVoxels; ++x) {
                const Int3 sample = *coordinate + Int3{x,y,z};
                if (!contains(sample) || !occupiedLocked(sample)) continue;
                result = std::min(
                    result,
                    distance(position, voxelBounds(sample).closestPoint(position)));
            }
    return std::clamp(result, 0.0F, maximumDistance);
}

Vec3 Volume::clearanceGradient(Int3 coordinate, float maximumDistance) const {
    if (!contains(coordinate) || !std::isfinite(maximumDistance) ||
        maximumDistance <= 0.0F)
        return {};
    std::shared_lock lock(mutex_);
    const auto sample = [&](Int3 offset) {
        const Int3 neighbour = coordinate + offset;
        return contains(neighbour)
                   ? clearanceLocked(neighbour, maximumDistance)
                   : 0.0F;
    };
    return Vec3{sample({1,0,0}) - sample({-1,0,0}),
                sample({0,1,0}) - sample({0,-1,0}),
                sample({0,0,1}) - sample({0,0,-1})}.normalized();
}

ClearanceFieldStats Volume::clearanceFieldStats() const {
    std::shared_lock lock(mutex_);
    return clearanceField_->stats();
}

void Volume::clearClearanceFieldCache() const {
    std::shared_lock lock(mutex_);
    clearanceField_->clear();
}

std::vector<Int3> Volume::freeNeighbours(Int3 coordinate, int connectivity, float radius) const {
    connectivity = connectivity == 6 || connectivity == 18 ? connectivity : 26;
    std::vector<Int3> result;
    result.reserve(static_cast<std::size_t>(connectivity));
    std::shared_lock lock(mutex_);
    for (std::int32_t z = -1; z <= 1; ++z)
        for (std::int32_t y = -1; y <= 1; ++y)
            for (std::int32_t x = -1; x <= 1; ++x) {
                const int axes = (x != 0) + (y != 0) + (z != 0);
                if (axes == 0 || (connectivity == 6 && axes != 1) || (connectivity == 18 && axes == 3)) continue;
                const Int3 neighbour = coordinate + Int3{x, y, z};
                if (traversableLocked(neighbour, radius)) result.push_back(neighbour);
            }
    return result;
}

std::optional<Int3> Volume::closestFree(Vec3 point, float radius, std::size_t maximumVisited) const {
    auto origin = worldToVoxel(navigationBounds_.closestPoint(point));
    if (!origin) return std::nullopt;
    std::queue<Int3> pending;
    std::unordered_set<Int3, Int3Hash> visited;
    pending.push(*origin);
    visited.insert(*origin);
    constexpr std::array<Int3, 6> directions{{{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}}};
    while (!pending.empty() && visited.size() <= maximumVisited) {
        const Int3 current = pending.front(); pending.pop();
        if (traversable(current, radius)) return current;
        for (const Int3 direction : directions) {
            const Int3 next = current + direction;
            if (contains(next) && visited.insert(next).second) pending.push(next);
        }
    }
    return std::nullopt;
}

std::vector<Int3> Volume::occupiedVoxels() const {
    std::shared_lock lock(mutex_);
    std::vector<Int3> result;
    result.reserve(storage_->occupied.size() +
                   storage_->dynamicOcclusionCounts.size());
    storage_->occupied.appendTo(result);
    storage_->dynamicOcclusionCounts.forEach(
        [&](Int3 coordinate, std::size_t count) {
            if (count > 0 && !storage_->occupied.contains(coordinate))
                result.push_back(coordinate);
        });
    return result;
}

std::uint64_t Volume::leafMask(Int3 leafCoordinate) const {
    if (leafCoordinate.x < 0 || leafCoordinate.y < 0 || leafCoordinate.z < 0) return 0;
    std::shared_lock lock(mutex_);
    return storage_->leafMasks.get(spatialEncode(leafCoordinate)).value_or(0);
}

std::size_t Volume::hierarchyLayerCount() const {
    std::shared_lock lock(mutex_);
    return storage_->hierarchyChildMasks.size();
}

std::uint8_t Volume::occupiedChildrenMask(
    LayerIndex layer, SpatialCode parentCode) const {
    std::shared_lock lock(mutex_);
    if (layer >= storage_->hierarchyChildMasks.size()) return 0;
    return storage_->hierarchyChildMasks[layer].get(parentCode).value_or(0);
}

std::uint8_t Volume::fullyOccupiedChildrenMask(
    LayerIndex layer, SpatialCode parentCode) const {
    std::shared_lock lock(mutex_);
    if (layer >= storage_->hierarchyFullChildMasks.size()) return 0;
    return storage_->hierarchyFullChildMasks[layer].get(parentCode)
        .value_or(0);
}

std::vector<HierarchyLayerStats> Volume::hierarchyStats() const {
    std::shared_lock lock(mutex_);
    std::vector<HierarchyLayerStats> result;
    result.reserve(storage_->hierarchyChildMasks.size());
    std::uint32_t scale = 2;
    for (std::size_t layer = 0;
         layer < storage_->hierarchyChildMasks.size(); ++layer) {
        const auto& nodes = storage_->hierarchyChildMasks[layer];
        const auto& fullNodes = storage_->hierarchyFullChildMasks[layer];
        std::size_t full{};
        fullNodes.forEach([&](SpatialCode code, std::uint8_t mask) {
            static_cast<void>(code);
            full += static_cast<std::size_t>(mask == 0xFFU);
        });
        result.push_back({static_cast<LayerIndex>(layer), scale, nodes.size(),
                          full});
        if (scale <= std::numeric_limits<std::uint32_t>::max() / 2U) scale *= 2U;
    }
    return result;
}

bool Volume::setOccupied(Int3 coordinate, bool value) {
    if (!contains(coordinate)) return false;
    std::unique_lock lock(mutex_);
    if (storage_->occupied.contains(coordinate) == value) return false;
    OccupancyDelta delta;
    delta.staticChanges.push_back({coordinate, value});
    delta.reportedChangeCount = 1;
    return applyOccupancyDeltaLocked(std::move(delta)) != 0;
}

std::size_t Volume::setOccupied(const Aabb& area, bool value) {
    if (!area.valid() || !area.intersects(navigationBounds_)) return 0;
    const auto first = worldToVoxel(navigationBounds_.closestPoint(area.min));
    const auto last = worldToVoxel(navigationBounds_.closestPoint(area.max));
    if (!first || !last) return 0;
    std::unique_lock lock(mutex_);
    OccupancyDelta delta;
    for (std::int32_t z = first->z; z <= last->z; ++z)
        for (std::int32_t y = first->y; y <= last->y; ++y)
            for (std::int32_t x = first->x; x <= last->x; ++x) {
                const Int3 coordinate{x,y,z};
                if (!voxelBounds(coordinate).intersects(area)) continue;
                if (storage_->occupied.contains(coordinate) == value) continue;
                delta.staticChanges.push_back({coordinate, value});
            }
    delta.reportedChangeCount = delta.staticChanges.size();
    return applyOccupancyDeltaLocked(std::move(delta));
}

std::size_t Volume::replaceOccupied(
    const Aabb& area, std::span<const Int3> occupiedCoordinates) {
    if (!area.valid() || !area.intersects(navigationBounds_)) return 0;
    std::unordered_set<Int3, Int3Hash> replacement;
    replacement.reserve(occupiedCoordinates.size());
    for (const Int3 coordinate : occupiedCoordinates) {
        if (!contains(coordinate) || !area.intersects(voxelBounds(coordinate)) ||
            !replacement.insert(coordinate).second)
            return 0;
    }
    const auto first = worldToVoxel(navigationBounds_.closestPoint(area.min));
    const auto last = worldToVoxel(navigationBounds_.closestPoint(area.max));
    if (!first || !last) return 0;

    std::unique_lock lock(mutex_);
    OccupancyDelta delta;
    for (std::int32_t z = first->z; z <= last->z; ++z)
        for (std::int32_t y = first->y; y <= last->y; ++y)
            for (std::int32_t x = first->x; x <= last->x; ++x) {
                const Int3 coordinate{x, y, z};
                if (!voxelBounds(coordinate).intersects(area)) continue;
                const bool desired = replacement.contains(coordinate);
                const bool staticOccupied =
                    storage_->occupied.contains(coordinate);
                if (desired == staticOccupied) continue;
                delta.staticChanges.push_back({coordinate, desired});
            }
    delta.reportedChangeCount = delta.staticChanges.size();
    return applyOccupancyDeltaLocked(std::move(delta));
}

ReachabilityPruneResult Volume::retainReachableFrom(
    std::span<const Vec3> seeds, float agentRadius,
    std::size_t maximumVisitedVoxels) {
    ReachabilityPruneResult result;
    if (seeds.empty() || !std::isfinite(agentRadius) || agentRadius < 0.0F ||
        maximumVisitedVoxels == 0)
        return result;
    const std::uint64_t voxelCount = static_cast<std::uint64_t>(dimensions_.x) *
        static_cast<std::uint64_t>(dimensions_.y) *
        static_cast<std::uint64_t>(dimensions_.z);
    if (voxelCount > maximumVisitedVoxels) {
        result.status = ReachabilityPruneStatus::budgetExceeded;
        return result;
    }
    std::vector<Int3> seedCoordinates;
    seedCoordinates.reserve(seeds.size());
    for (const Vec3 seed : seeds) {
        if (!seed.finite()) return result;
        const auto coordinate = worldToVoxel(seed);
        if (coordinate) seedCoordinates.push_back(*coordinate);
    }

    std::unique_lock lock(mutex_);
    std::queue<Int3> pending;
    std::unordered_set<Int3, Int3Hash> reachable;
    for (const Int3 seed : seedCoordinates)
        if (!occupiedLocked(seed) &&
            clearanceLocked(seed, agentRadius + voxelSize_) > agentRadius &&
            reachable.insert(seed).second)
            pending.push(seed);
    if (pending.empty()) {
        result.status = ReachabilityPruneStatus::noValidSeed;
        return result;
    }
    constexpr std::array<Int3, 6> neighbours{{
        {1, 0, 0}, {-1, 0, 0}, {0, 1, 0},
        {0, -1, 0}, {0, 0, 1}, {0, 0, -1}}};
    while (!pending.empty()) {
        const Int3 current = pending.front();
        pending.pop();
        for (const Int3 offset : neighbours) {
            const Int3 next = current + offset;
            if (!contains(next) || reachable.contains(next) ||
                occupiedLocked(next) ||
                clearanceLocked(next, agentRadius + voxelSize_) <= agentRadius)
                continue;
            reachable.insert(next);
            pending.push(next);
        }
    }
    result.reachableVoxelCount = reachable.size();
    OccupancyDelta delta;
    for (std::int32_t z = 0; z < dimensions_.z; ++z)
        for (std::int32_t y = 0; y < dimensions_.y; ++y)
            for (std::int32_t x = 0; x < dimensions_.x; ++x) {
                const Int3 coordinate{x, y, z};
                if (!occupiedLocked(coordinate) &&
                    !reachable.contains(coordinate)) {
                    delta.staticChanges.push_back({coordinate, true});
                    ++result.prunedVoxelCount;
                }
            }
    if (result.prunedVoxelCount > 0) {
        delta.reportedChangeCount = result.prunedVoxelCount;
        delta.rebuildDerivedState = true;
        static_cast<void>(applyOccupancyDeltaLocked(std::move(delta)));
    }
    result.status = ReachabilityPruneStatus::success;
    return result;
}

void Volume::invalidateClearanceFieldLocked(Int3 minimum, Int3 maximum) {
    clearanceField_->invalidate(minimum, maximum, voxelSize_);
}

void Volume::updateClearanceFieldLocked(
    const std::vector<std::pair<Int3, bool>>& changes) {
    clearanceField_->updateOccupancy(changes);
}

void Volume::rebuildClearanceFieldLocked() {
    std::unordered_set<Int3, Int3Hash> occupiedVoxels;
    occupiedVoxels.reserve(storage_->occupied.size() +
                           storage_->dynamicOcclusionCounts.size());
    storage_->occupied.copyTo(occupiedVoxels);
    storage_->dynamicOcclusionCounts.forEach(
        [&](Int3 coordinate, std::size_t count) {
            if (count > 0) occupiedVoxels.insert(coordinate);
        });
    clearanceField_->rebuild(occupiedVoxels);
}

void Volume::rebuildHierarchyLocked() {
    PagedSpatialMap<std::uint64_t> rebuiltLeafMasks;
    std::unordered_set<Int3, Int3Hash> occupiedVoxels;
    occupiedVoxels.reserve(storage_->occupied.size() +
                           storage_->dynamicOcclusionCounts.size());
    storage_->occupied.copyTo(occupiedVoxels);
    storage_->dynamicOcclusionCounts.forEach(
        [&](Int3 coordinate, std::size_t count) {
            if (count > 0) occupiedVoxels.insert(coordinate);
        });

    for (const Int3 coordinate : occupiedVoxels) {
        const Int3 leaf{coordinate.x / 4, coordinate.y / 4, coordinate.z / 4};
        const auto bit = static_cast<unsigned>((coordinate.x & 3) + ((coordinate.y & 3) << 2) + ((coordinate.z & 3) << 4));
        const SpatialCode code = spatialEncode(leaf);
        rebuiltLeafMasks.set(
            code, rebuiltLeafMasks.get(code).value_or(0) |
                      (std::uint64_t{1} << bit));
    }

    std::vector<PagedSpatialMap<std::uint8_t>> rebuiltHierarchy;
    std::vector<PagedSpatialMap<std::uint8_t>> rebuiltFullHierarchy;
    std::vector<std::size_t> rebuiltOccupiedNodesPerLayer;
    std::unordered_set<Int3, Int3Hash> current = std::move(occupiedVoxels);
    std::unordered_set<Int3, Int3Hash> fullyOccupied = current;
    std::uint32_t scale = 1;
    const auto maximumDimension = static_cast<std::uint32_t>(
        std::max({dimensions_.x, dimensions_.y, dimensions_.z}));
    while (scale < maximumDimension) {
        PagedSpatialMap<std::uint8_t> childMasks;
        PagedSpatialMap<std::uint8_t> fullChildMasks;
        std::unordered_set<Int3, Int3Hash> parent;
        parent.reserve(current.size());
        for (const Int3 node : current) {
            const Int3 parentCoordinate{node.x / 2, node.y / 2, node.z / 2};
            const auto child = static_cast<unsigned>(
                (node.x & 1) | ((node.y & 1) << 1) | ((node.z & 1) << 2));
            const SpatialCode code = spatialEncode(parentCoordinate);
            childMasks.set(
                code, static_cast<std::uint8_t>(
                          childMasks.get(code).value_or(0) | (1U << child)));
            parent.insert(parentCoordinate);
        }
        for (const Int3 node : fullyOccupied) {
            const Int3 parentCoordinate{node.x / 2, node.y / 2, node.z / 2};
            const auto child = static_cast<unsigned>(
                (node.x & 1) | ((node.y & 1) << 1) | ((node.z & 1) << 2));
            const SpatialCode code = spatialEncode(parentCoordinate);
            fullChildMasks.set(
                code, static_cast<std::uint8_t>(
                          fullChildMasks.get(code).value_or(0) |
                          (1U << child)));
        }
        std::unordered_set<Int3, Int3Hash> fullyOccupiedParents;
        fullyOccupiedParents.reserve(fullChildMasks.size());
        fullChildMasks.forEach(
            [&](SpatialCode spatialCode, std::uint8_t mask) {
                if (mask == 0xFFU)
                    fullyOccupiedParents.insert(spatialDecode(spatialCode));
            });
        rebuiltOccupiedNodesPerLayer.push_back(childMasks.size());
        rebuiltHierarchy.push_back(std::move(childMasks));
        rebuiltFullHierarchy.push_back(std::move(fullChildMasks));
        current = std::move(parent);
        fullyOccupied = std::move(fullyOccupiedParents);
        scale *= 2U;
    }
    storage_->leafMasks.swap(rebuiltLeafMasks);
    storage_->hierarchyChildMasks.swap(rebuiltHierarchy);
    storage_->hierarchyFullChildMasks.swap(rebuiltFullHierarchy);
    storage_->occupiedNodesPerLayer.swap(rebuiltOccupiedNodesPerLayer);
    fullHierarchyRebuildCount_.fetch_add(1);
    lastIncrementalHierarchyNodesTouched_.store(0);
}

void Volume::updateHierarchyLocked(std::span<const Int3> changedCoordinates) {
    if (changedCoordinates.empty()) return;
    std::size_t touched{};
    std::unordered_set<Int3, Int3Hash> uniqueCoordinates(
        changedCoordinates.begin(), changedCoordinates.end());

    for (const Int3 coordinate : uniqueCoordinates) {
        const Int3 leaf{coordinate.x / 4, coordinate.y / 4, coordinate.z / 4};
        const SpatialCode leafCode = spatialEncode(leaf);
        const auto bit = static_cast<unsigned>(
            (coordinate.x & 3) + ((coordinate.y & 3) << 2) +
            ((coordinate.z & 3) << 4));
        std::uint64_t mask = storage_->leafMasks.get(leafCode).value_or(0);
        if (occupiedLocked(coordinate)) mask |= std::uint64_t{1} << bit;
        else mask &= ~(std::uint64_t{1} << bit);
        if (mask == 0)
            static_cast<void>(storage_->leafMasks.erase(leafCode));
        else
            storage_->leafMasks.set(leafCode, mask);

        Int3 child = coordinate;
        bool occupiedChild = occupiedLocked(coordinate);
        bool fullChild = occupiedChild;
        for (std::size_t layer = 0;
             layer < storage_->hierarchyChildMasks.size(); ++layer) {
            const Int3 parent{child.x / 2, child.y / 2, child.z / 2};
            const auto childIndex = static_cast<unsigned>(
                (child.x & 1) | ((child.y & 1) << 1) | ((child.z & 1) << 2));
            const std::uint8_t childBit = static_cast<std::uint8_t>(1U << childIndex);
            const SpatialCode parentCode = spatialEncode(parent);

            std::uint8_t occupiedMask =
                storage_->hierarchyChildMasks[layer].get(parentCode)
                    .value_or(0);
            if (occupiedChild) occupiedMask |= childBit;
            else occupiedMask &= static_cast<std::uint8_t>(~childBit);
            if (occupiedMask == 0)
                static_cast<void>(
                    storage_->hierarchyChildMasks[layer].erase(parentCode));
            else
                storage_->hierarchyChildMasks[layer].set(
                    parentCode, occupiedMask);

            std::uint8_t fullMask =
                storage_->hierarchyFullChildMasks[layer].get(parentCode)
                    .value_or(0);
            if (fullChild) fullMask |= childBit;
            else fullMask &= static_cast<std::uint8_t>(~childBit);
            if (fullMask == 0)
                static_cast<void>(
                    storage_->hierarchyFullChildMasks[layer].erase(parentCode));
            else
                storage_->hierarchyFullChildMasks[layer].set(
                    parentCode, fullMask);

            occupiedChild = occupiedMask != 0;
            fullChild = fullMask == 0xFFU;
            child = parent;
            ++touched;
        }
    }
    storage_->occupiedNodesPerLayer.resize(
        storage_->hierarchyChildMasks.size());
    for (std::size_t layer = 0;
         layer < storage_->hierarchyChildMasks.size(); ++layer)
        storage_->occupiedNodesPerLayer[layer] =
            storage_->hierarchyChildMasks[layer].size();
    incrementalHierarchyUpdateCount_.fetch_add(1);
    lastIncrementalHierarchyNodesTouched_.store(touched);
}

SvoStats Volume::stats() const {
    std::shared_lock lock(mutex_);
    std::size_t occupiedCount = storage_->occupied.size();
    storage_->dynamicOcclusionCounts.forEach(
        [&](Int3 coordinate, std::size_t count) {
            occupiedCount += static_cast<std::size_t>(
                count > 0 && !storage_->occupied.contains(coordinate));
        });
    return {dimensions_, static_cast<std::uint64_t>(dimensions_.x) * static_cast<std::uint64_t>(dimensions_.y) *
                         static_cast<std::uint64_t>(dimensions_.z), occupiedCount,
            storage_->leafMasks.size(), storage_->occupiedNodesPerLayer,
            revision_.load(), fullHierarchyRebuildCount_.load(),
            incrementalHierarchyUpdateCount_.load(),
            lastIncrementalHierarchyNodesTouched_.load()};
}

std::shared_ptr<const Volume> Volume::immutableSnapshot() const {
    std::shared_lock lock(mutex_);
    auto result = std::shared_ptr<Volume>(new Volume(
        id_, volumeBounds_, navigationBounds_, voxelSize_, dimensions_,
        maximumPropagatedVoxelCount_, maximumPropagatedDistance_, storage_,
        clearanceField_));
    result->revision_.store(revision_.load());
    result->fullHierarchyRebuildCount_.store(fullHierarchyRebuildCount_.load());
    result->incrementalHierarchyUpdateCount_.store(
        incrementalHierarchyUpdateCount_.load());
    result->lastIncrementalHierarchyNodesTouched_.store(
        lastIncrementalHierarchyNodesTouched_.load());
    return result;
}

bool Volume::serialize(std::ostream& output) const {
    static_assert(sizeof(float) == sizeof(std::uint32_t));
    constexpr std::array<char,8> magic{'N','A','V','3','D','S','V','O'};
    std::shared_lock lock(mutex_);
    output.write(magic.data(), static_cast<std::streamsize>(magic.size()));
    writeU32(output, 2);
    writeU64(output, id_);
    for (const float value : {volumeBounds_.min.x, volumeBounds_.min.y, volumeBounds_.min.z,
                              volumeBounds_.max.x, volumeBounds_.max.y, volumeBounds_.max.z, voxelSize_})
        writeFloat(output, value);
    writeU64(output, static_cast<std::uint64_t>(storage_->occupied.size()));
    std::vector<Int3> ordered;
    ordered.reserve(storage_->occupied.size());
    storage_->occupied.appendTo(ordered);
    std::sort(ordered.begin(), ordered.end(), [](Int3 lhs, Int3 rhs) {
        if (lhs.z != rhs.z) return lhs.z < rhs.z;
        if (lhs.y != rhs.y) return lhs.y < rhs.y;
        return lhs.x < rhs.x;
    });
    for (const Int3 coordinate : ordered) {
        writeU32(output, static_cast<std::uint32_t>(coordinate.x));
        writeU32(output, static_cast<std::uint32_t>(coordinate.y));
        writeU32(output, static_cast<std::uint32_t>(coordinate.z));
    }
    return static_cast<bool>(output);
}

BuildResult Volume::deserialize(std::istream& input, const SerializationLimits& limits) {
    if (limits.maximumVoxelCount == 0 || limits.maximumOccupiedVoxelCount == 0)
        return {{}, BuildError::invalidData, "serialization limits must be non-zero"};
    constexpr std::array<char,8> expected{'N','A','V','3','D','S','V','O'};
    std::array<char,8> magic{};
    input.read(magic.data(), static_cast<std::streamsize>(magic.size()));
    std::uint32_t version{};
    if (!input || magic != expected || !readU32(input, version) ||
        (version != 1 && version != 2))
        return {{}, BuildError::invalidData, "invalid Navigation SVO header"};
    VolumeId persistedId{};
    if (version == 2 && (!readU64(input, persistedId) || persistedId == 0 ||
                         persistedId == std::numeric_limits<VolumeId>::max()))
        return {{}, BuildError::invalidData, "invalid persisted Navigation volume ID"};
    std::array<float,7> values{};
    for (float& value : values) if (!readFloat(input, value)) return {{}, BuildError::ioFailure, "truncated Navigation SVO header"};
    const Aabb bounds{{values[0],values[1],values[2]},{values[3],values[4],values[5]}};
    BuildResult result = create(bounds, {values[6], 0.0F, limits.maximumVoxelCount});
    if (!result) return result;
    if (version == 2) {
        result.volume->id_ = persistedId;
        reserveVolumeId(persistedId);
    }
    std::uint64_t count{};
    if (!readU64(input, count)) return {{}, BuildError::ioFailure, "missing occupied voxel count"};
    const auto stats = result.volume->stats();
    if (count > limits.maximumOccupiedVoxelCount || count > stats.voxelCount)
        return {{}, BuildError::invalidData, "occupied voxel count exceeds configured limits"};
    {
        std::unique_lock lock(result.volume->mutex_);
        result.volume->storage_->occupied.reserve(
            static_cast<std::size_t>(count));
        for (std::uint64_t index = 0; index < count; ++index) {
            std::uint32_t x{}, y{}, z{};
            if (!readU32(input, x) || !readU32(input, y) || !readU32(input, z))
                return {{}, BuildError::ioFailure, "truncated occupied voxel data"};
            if (x > static_cast<std::uint32_t>(std::numeric_limits<std::int32_t>::max()) ||
                y > static_cast<std::uint32_t>(std::numeric_limits<std::int32_t>::max()) ||
                z > static_cast<std::uint32_t>(std::numeric_limits<std::int32_t>::max()))
                return {{}, BuildError::invalidData, "voxel coordinate overflow"};
            const Int3 coordinate{static_cast<std::int32_t>(x), static_cast<std::int32_t>(y), static_cast<std::int32_t>(z)};
            if (!result.volume->contains(coordinate) ||
                !result.volume->storage_->occupied.insert(coordinate))
                return {{}, BuildError::invalidData, "invalid or duplicate occupied voxel"};
        }
        result.volume->rebuildHierarchyLocked();
        result.volume->rebuildClearanceFieldLocked();
    }
    return result;
}

} // namespace beyond_the_stars
