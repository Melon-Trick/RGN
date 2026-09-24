#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/world/clearance/distance_propagation.h>
#include <beyond_the_stars/world/clearance/volume_clearance_field.h>
#include <beyond_the_stars/world/geometry/voxel_grid_geometry.h>
#include <beyond_the_stars/world/occupancy/volume_occupancy_view.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <utility>
#include <vector>

namespace beyond_the_stars::detail {
namespace {

bool intervalsOverlap(std::int64_t firstMinimum,
                      std::int64_t firstMaximum,
                      std::int64_t secondMinimum,
                      std::int64_t secondMaximum) noexcept {
    return firstMaximum >= secondMinimum && secondMaximum >= firstMinimum;
}

float exactObstacleDistance(Vec3 position,
                            Int3 coordinate,
                            float result,
                            float voxelSize,
                            Int3 dimensions,
                            Vec3 origin,
                            const VolumeOccupancyView& occupancy) {
    // The caller has already clipped result against the requested world boundary.
    // Empty static AND dynamic occupancy needs no voxel search; this observation is
    // made through the same locked/snapshotted view as the exact fallback below.
    if (occupancy.empty())
        return result;
    const auto radiusInVoxels = static_cast<std::int32_t>(std::ceil(result / voxelSize)) + 1;
    for (std::int32_t z = -radiusInVoxels; z <= radiusInVoxels; ++z)
        for (std::int32_t y = -radiusInVoxels; y <= radiusInVoxels; ++y)
            for (std::int32_t x = -radiusInVoxels; x <= radiusInVoxels; ++x) {
                const Int3 sample = coordinate + Int3{x, y, z};
                if (!gridContains(dimensions, sample) || !occupancy.occupied(sample))
                    continue;
                result = std::min(
                    result,
                    distance(position,
                             gridVoxelBounds(origin, voxelSize, sample).closestPoint(position)));
            }
    return result;
}

} // namespace

VolumeClearanceField::VolumeClearanceField(Aabb volumeBounds,
                                           Aabb navigationBounds,
                                           Int3 dimensions,
                                           float voxelSize,
                                           std::uint64_t maximumPropagatedVoxelCount,
                                           float maximumPropagatedDistance)
    : volumeBounds_(volumeBounds), navigationOrigin_(navigationBounds.min), dimensions_(dimensions),
      voxelSize_(voxelSize), maximumPropagatedDistance_(maximumPropagatedDistance) {
    const auto voxelCount = static_cast<std::uint64_t>(dimensions.x)
                            * static_cast<std::uint64_t>(dimensions.y)
                            * static_cast<std::uint64_t>(dimensions.z);
    if (maximumPropagatedVoxelCount != 0 && voxelCount <= maximumPropagatedVoxelCount)
        propagation_ = std::make_unique<clearance_detail::DistancePropagation>(
            dimensions, maximumPropagatedDistance / voxelSize);
}

VolumeClearanceField::~VolumeClearanceField() = default;

// The source must be locked before copying its members, so assignments in the
// body are required rather than an unlocked member-initializer list.
// NOLINTBEGIN(cppcoreguidelines-prefer-member-initializer)
VolumeClearanceField::VolumeClearanceField(const VolumeClearanceField& other) {
    std::lock_guard lock(other.mutex_);
    volumeBounds_ = other.volumeBounds_;
    navigationOrigin_ = other.navigationOrigin_;
    dimensions_ = other.dimensions_;
    voxelSize_ = other.voxelSize_;
    maximumPropagatedDistance_ = other.maximumPropagatedDistance_;
    tiles_ = other.tiles_;
    if (other.propagation_)
        propagation_ = std::make_unique<clearance_detail::DistancePropagation>(*other.propagation_);
    cachedSampleCount_ = other.cachedSampleCount_;
    queryCount_ = other.queryCount_;
    hitCount_ = other.hitCount_;
    missCount_ = other.missCount_;
    invalidationCount_ = other.invalidationCount_;
    invalidatedTileCount_ = other.invalidatedTileCount_;
    propagationUpdateCount_ = other.propagationUpdateCount_;
    propagationWorkItemCount_ = other.propagationWorkItemCount_;
}
// NOLINTEND(cppcoreguidelines-prefer-member-initializer)

float VolumeClearanceField::clearance(Int3 coordinate,
                                      float maximumDistance,
                                      const VolumeOccupancyView& occupancy) {
    if (const auto cached = lookup(coordinate, maximumDistance))
        return *cached;

    float result{};
    if (!occupancy.occupied(coordinate)) {
        const Vec3 center = gridVoxelCenter(navigationOrigin_, voxelSize_, coordinate);
        result = std::min({maximumDistance,
                           center.x - volumeBounds_.min.x,
                           volumeBounds_.max.x - center.x,
                           center.y - volumeBounds_.min.y,
                           volumeBounds_.max.y - center.y,
                           center.z - volumeBounds_.min.z,
                           volumeBounds_.max.z - center.z});
        if (result > 0.0F) {
            if (const auto propagated = propagatedDistance(coordinate, result)) {
                result = std::min(result, *propagated);
            } else {
                result = exactObstacleDistance(center,
                                               coordinate,
                                               result,
                                               voxelSize_,
                                               dimensions_,
                                               navigationOrigin_,
                                               occupancy);
            }
        }
    }
    result = std::clamp(result, 0.0F, maximumDistance);
    store(coordinate, maximumDistance, result);
    return result;
}

float VolumeClearanceField::clearanceAt(Vec3 position,
                                        Int3 coordinate,
                                        float maximumDistance,
                                        const VolumeOccupancyView& occupancy) const {
    if (occupancy.occupied(coordinate))
        return 0.0F;
    float result = std::min({maximumDistance,
                             position.x - volumeBounds_.min.x,
                             volumeBounds_.max.x - position.x,
                             position.y - volumeBounds_.min.y,
                             volumeBounds_.max.y - position.y,
                             position.z - volumeBounds_.min.z,
                             volumeBounds_.max.z - position.z});
    if (result <= 0.0F)
        return 0.0F;

    // A propagated obstacle is a conservative upper bound for the exact
    // point query. Starting from that bound keeps the exhaustive search exact
    // while avoiding a cube whose radius is the caller's full horizon.
    {
        std::lock_guard lock(mutex_);
        if (propagation_ && propagation_->valid()) {
            const auto closest = propagation_->closestObstacle(coordinate);
            if (closest && occupancy.occupied(*closest)) {
                result = std::min(result,
                                  distance(position,
                                           gridVoxelBounds(navigationOrigin_, voxelSize_, *closest)
                                               .closestPoint(position)));
            }
        }
    }
    result = exactObstacleDistance(
        position, coordinate, result, voxelSize_, dimensions_, navigationOrigin_, occupancy);
    return std::clamp(result, 0.0F, maximumDistance);
}

Vec3 VolumeClearanceField::gradient(Int3 coordinate,
                                    float maximumDistance,
                                    const VolumeOccupancyView& occupancy) {
    const auto sample = [&](Int3 offset) {
        const Int3 neighbour = coordinate + offset;
        return gridContains(dimensions_, neighbour)
                   ? clearance(neighbour, maximumDistance, occupancy)
                   : 0.0F;
    };
    return Vec3{sample({1, 0, 0}) - sample({-1, 0, 0}),
                sample({0, 1, 0}) - sample({0, -1, 0}),
                sample({0, 0, 1}) - sample({0, 0, -1})}
        .normalized();
}

Int3 VolumeClearanceField::tileCoordinate(Int3 coordinate) noexcept {
    return {coordinate.x / tileWidth, coordinate.y / tileWidth, coordinate.z / tileWidth};
}

std::size_t VolumeClearanceField::sampleIndex(Int3 coordinate) noexcept {
    const auto x = static_cast<std::size_t>(coordinate.x % tileWidth);
    const auto y = static_cast<std::size_t>(coordinate.y % tileWidth);
    const auto z = static_cast<std::size_t>(coordinate.z % tileWidth);
    return x + y * static_cast<std::size_t>(tileWidth)
           + z * static_cast<std::size_t>(tileWidth * tileWidth);
}

std::optional<float> VolumeClearanceField::lookup(Int3 coordinate, float maximumDistance) {
    std::lock_guard lock(mutex_);
    ++queryCount_;
    const auto found = tiles_.find(tileCoordinate(coordinate));
    if (found != tiles_.end()) {
        const Sample& sample = found->second.samples[sampleIndex(coordinate)];
        if (sample.valid && sample.maximumDistance >= maximumDistance) {
            ++hitCount_;
            return std::min(sample.distance, maximumDistance);
        }
    }
    ++missCount_;
    return std::nullopt;
}

std::optional<float> VolumeClearanceField::propagatedDistance(Int3 coordinate,
                                                              float maximumDistance) const {
    std::lock_guard lock(mutex_);
    if (!propagation_ || !propagation_->valid() || maximumDistance > maximumPropagatedDistance_)
        return std::nullopt;
    return std::min(maximumDistance, propagation_->distanceInVoxels(coordinate) * voxelSize_);
}

void VolumeClearanceField::store(Int3 coordinate, float maximumDistance, float distanceValue) {
    std::lock_guard lock(mutex_);
    Tile& tile = tiles_[tileCoordinate(coordinate)];
    Sample& sample = tile.samples[sampleIndex(coordinate)];
    if (sample.valid && sample.maximumDistance >= maximumDistance)
        return;
    if (!sample.valid) {
        sample.valid = true;
        ++tile.validSampleCount;
        ++cachedSampleCount_;
    }
    sample.distance = std::clamp(distanceValue, 0.0F, maximumDistance);
    sample.maximumDistance = maximumDistance;
    tile.maximumInfluenceDistance = std::max(tile.maximumInfluenceDistance, sample.distance);
}

bool VolumeClearanceField::intersectsInfluence(
    Int3 tile, float influenceDistance, Int3 minimum, Int3 maximum, float voxelSize) noexcept {
    const auto influence = static_cast<std::int64_t>(std::ceil(influenceDistance / voxelSize)) + 1;
    const std::int64_t tileMinimumX = static_cast<std::int64_t>(tile.x) * tileWidth;
    const std::int64_t tileMinimumY = static_cast<std::int64_t>(tile.y) * tileWidth;
    const std::int64_t tileMinimumZ = static_cast<std::int64_t>(tile.z) * tileWidth;
    const std::int64_t tileMaximumX = tileMinimumX + tileWidth - 1;
    const std::int64_t tileMaximumY = tileMinimumY + tileWidth - 1;
    const std::int64_t tileMaximumZ = tileMinimumZ + tileWidth - 1;
    return intervalsOverlap(tileMinimumX,
                            tileMaximumX,
                            static_cast<std::int64_t>(minimum.x) - influence,
                            static_cast<std::int64_t>(maximum.x) + influence)
           && intervalsOverlap(tileMinimumY,
                               tileMaximumY,
                               static_cast<std::int64_t>(minimum.y) - influence,
                               static_cast<std::int64_t>(maximum.y) + influence)
           && intervalsOverlap(tileMinimumZ,
                               tileMaximumZ,
                               static_cast<std::int64_t>(minimum.z) - influence,
                               static_cast<std::int64_t>(maximum.z) + influence);
}

void VolumeClearanceField::invalidate(Int3 minimum, Int3 maximum) {
    std::lock_guard lock(mutex_);
    ++invalidationCount_;
    for (auto iterator = tiles_.begin(); iterator != tiles_.end();) {
        if (!intersectsInfluence(iterator->first,
                                 iterator->second.maximumInfluenceDistance,
                                 minimum,
                                 maximum,
                                 voxelSize_)) {
            ++iterator;
            continue;
        }
        cachedSampleCount_ -= iterator->second.validSampleCount;
        ++invalidatedTileCount_;
        iterator = tiles_.erase(iterator);
    }
}

void VolumeClearanceField::clear() {
    std::lock_guard lock(mutex_);
    if (!tiles_.empty()) {
        ++invalidationCount_;
        invalidatedTileCount_ += tiles_.size();
    }
    tiles_.clear();
    cachedSampleCount_ = 0;
}

void VolumeClearanceField::updateOccupancy(const std::vector<std::pair<Int3, bool>>& changes) {
    std::lock_guard lock(mutex_);
    if (!propagation_ || changes.empty())
        return;
    bool changed{};
    for (const auto& [coordinate, occupied] : changes)
        changed |= propagation_->setOccupied(coordinate, occupied);
    if (!changed)
        return;
    propagation_->update();
    ++propagationUpdateCount_;
    propagationWorkItemCount_ += propagation_->lastUpdateWorkItemCount();
}

void VolumeClearanceField::rebuild(const VolumeOccupancyView& occupancy) {
    std::lock_guard lock(mutex_);
    if (!propagation_)
        return;
    propagation_ = std::make_unique<clearance_detail::DistancePropagation>(
        dimensions_, maximumPropagatedDistance_ / voxelSize_);
    occupancy.forEachOccupied(
        [&](Int3 coordinate) { static_cast<void>(propagation_->setOccupied(coordinate, true)); });
    propagation_->update();
    ++propagationUpdateCount_;
    propagationWorkItemCount_ += propagation_->lastUpdateWorkItemCount();
}

ClearanceFieldStats VolumeClearanceField::stats() const {
    std::lock_guard lock(mutex_);
    const bool propagationEnabled = propagation_ && propagation_->valid();
    std::size_t propagatedVoxelCount{};
    if (propagationEnabled) {
        const Int3 dimensions = propagation_->dimensions();
        propagatedVoxelCount = static_cast<std::size_t>(dimensions.x)
                               * static_cast<std::size_t>(dimensions.y)
                               * static_cast<std::size_t>(dimensions.z);
    }
    return {tiles_.size(),
            cachedSampleCount_,
            queryCount_,
            hitCount_,
            missCount_,
            invalidationCount_,
            invalidatedTileCount_,
            propagatedVoxelCount,
            propagationUpdateCount_,
            propagationWorkItemCount_,
            propagationEnabled};
}

} // namespace beyond_the_stars::detail
