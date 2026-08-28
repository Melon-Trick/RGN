#include <BeyondTheStars/Navigation/ClearanceField.h>

#include <DistancePropagation.h>

#include <algorithm>
#include <cmath>
#include <limits>

namespace beyond_the_stars {
namespace {

bool intervalsOverlap(
    std::int64_t firstMinimum, std::int64_t firstMaximum,
    std::int64_t secondMinimum, std::int64_t secondMaximum) noexcept {
    return firstMaximum >= secondMinimum && secondMaximum >= firstMinimum;
}

} // namespace

ClearanceFieldCache::ClearanceFieldCache(
    Int3 dimensions, float voxelSize,
    std::uint64_t maximumPropagatedVoxelCount,
    float maximumPropagatedDistance)
    : dimensions_(dimensions), voxelSize_(voxelSize),
      maximumPropagatedDistance_(maximumPropagatedDistance) {
    const auto voxelCount = static_cast<std::uint64_t>(dimensions.x) *
                            static_cast<std::uint64_t>(dimensions.y) *
                            static_cast<std::uint64_t>(dimensions.z);
    if (maximumPropagatedVoxelCount != 0 &&
        voxelCount <= maximumPropagatedVoxelCount)
        propagation_ =
            std::make_unique<distance_backend::DistancePropagation>(
                dimensions, maximumPropagatedDistance / voxelSize);
}

ClearanceFieldCache::~ClearanceFieldCache() = default;

ClearanceFieldCache::ClearanceFieldCache(const ClearanceFieldCache& other) {
    std::lock_guard lock(other.mutex_);
    dimensions_ = other.dimensions_;
    voxelSize_ = other.voxelSize_;
    maximumPropagatedDistance_ = other.maximumPropagatedDistance_;
    tiles_ = other.tiles_;
    if (other.propagation_)
        propagation_ =
            std::make_unique<distance_backend::DistancePropagation>(
                *other.propagation_);
    cachedSampleCount_ = other.cachedSampleCount_;
    queryCount_ = other.queryCount_;
    hitCount_ = other.hitCount_;
    missCount_ = other.missCount_;
    invalidationCount_ = other.invalidationCount_;
    invalidatedTileCount_ = other.invalidatedTileCount_;
    propagationUpdateCount_ = other.propagationUpdateCount_;
    propagationWorkItemCount_ = other.propagationWorkItemCount_;
}

Int3 ClearanceFieldCache::tileCoordinate(Int3 coordinate) noexcept {
    return {coordinate.x / tileWidth,
            coordinate.y / tileWidth,
            coordinate.z / tileWidth};
}

std::size_t ClearanceFieldCache::sampleIndex(Int3 coordinate) noexcept {
    const auto x = static_cast<std::size_t>(coordinate.x % tileWidth);
    const auto y = static_cast<std::size_t>(coordinate.y % tileWidth);
    const auto z = static_cast<std::size_t>(coordinate.z % tileWidth);
    return x + y * static_cast<std::size_t>(tileWidth) +
           z * static_cast<std::size_t>(tileWidth * tileWidth);
}

std::optional<float> ClearanceFieldCache::lookup(
    Int3 coordinate, float maximumDistance) {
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

std::optional<float> ClearanceFieldCache::propagatedDistance(
    Int3 coordinate, float maximumDistance) const {
    std::lock_guard lock(mutex_);
    if (!propagation_ || !propagation_->valid() ||
        maximumDistance > maximumPropagatedDistance_)
        return std::nullopt;
    return std::min(maximumDistance,
                    propagation_->distanceInVoxels(coordinate) * voxelSize_);
}

void ClearanceFieldCache::store(
    Int3 coordinate, float maximumDistance, float distance) {
    std::lock_guard lock(mutex_);
    Tile& tile = tiles_[tileCoordinate(coordinate)];
    Sample& sample = tile.samples[sampleIndex(coordinate)];
    if (sample.valid && sample.maximumDistance >= maximumDistance) return;
    if (!sample.valid) {
        sample.valid = true;
        ++tile.validSampleCount;
        ++cachedSampleCount_;
    }
    sample.distance = std::clamp(distance, 0.0F, maximumDistance);
    sample.maximumDistance = maximumDistance;
    tile.maximumInfluenceDistance = std::max(
        tile.maximumInfluenceDistance, sample.distance);
}

bool ClearanceFieldCache::intersectsInfluence(
    Int3 tile, float influenceDistance, Int3 minimum, Int3 maximum,
    float voxelSize) noexcept {
    const auto influence = static_cast<std::int64_t>(
        std::ceil(influenceDistance / voxelSize)) + 1;
    const std::int64_t tileMinimumX = static_cast<std::int64_t>(tile.x) * tileWidth;
    const std::int64_t tileMinimumY = static_cast<std::int64_t>(tile.y) * tileWidth;
    const std::int64_t tileMinimumZ = static_cast<std::int64_t>(tile.z) * tileWidth;
    const std::int64_t tileMaximumX = tileMinimumX + tileWidth - 1;
    const std::int64_t tileMaximumY = tileMinimumY + tileWidth - 1;
    const std::int64_t tileMaximumZ = tileMinimumZ + tileWidth - 1;
    return intervalsOverlap(
               tileMinimumX, tileMaximumX,
               static_cast<std::int64_t>(minimum.x) - influence,
               static_cast<std::int64_t>(maximum.x) + influence) &&
           intervalsOverlap(
               tileMinimumY, tileMaximumY,
               static_cast<std::int64_t>(minimum.y) - influence,
               static_cast<std::int64_t>(maximum.y) + influence) &&
           intervalsOverlap(
               tileMinimumZ, tileMaximumZ,
               static_cast<std::int64_t>(minimum.z) - influence,
               static_cast<std::int64_t>(maximum.z) + influence);
}

void ClearanceFieldCache::invalidate(
    Int3 minimum, Int3 maximum, float voxelSize) {
    std::lock_guard lock(mutex_);
    ++invalidationCount_;
    for (auto iterator = tiles_.begin(); iterator != tiles_.end();) {
        if (!intersectsInfluence(
                iterator->first, iterator->second.maximumInfluenceDistance,
                minimum, maximum, voxelSize)) {
            ++iterator;
            continue;
        }
        cachedSampleCount_ -= iterator->second.validSampleCount;
        ++invalidatedTileCount_;
        iterator = tiles_.erase(iterator);
    }
}

void ClearanceFieldCache::clear() {
    std::lock_guard lock(mutex_);
    if (!tiles_.empty()) {
        ++invalidationCount_;
        invalidatedTileCount_ += tiles_.size();
    }
    tiles_.clear();
    cachedSampleCount_ = 0;
}

void ClearanceFieldCache::updateOccupancy(
    const std::vector<std::pair<Int3, bool>>& changes) {
    std::lock_guard lock(mutex_);
    if (!propagation_ || changes.empty()) return;
    bool changed{};
    for (const auto& [coordinate, occupied] : changes)
        changed |= propagation_->setOccupied(coordinate, occupied);
    if (!changed) return;
    propagation_->update();
    ++propagationUpdateCount_;
    propagationWorkItemCount_ += propagation_->lastUpdateWorkItemCount();
}

void ClearanceFieldCache::rebuild(
    const std::unordered_set<Int3, Int3Hash>& occupied) {
    std::lock_guard lock(mutex_);
    if (!propagation_) return;
    propagation_ =
        std::make_unique<distance_backend::DistancePropagation>(
            dimensions_, maximumPropagatedDistance_ / voxelSize_);
    for (const Int3 coordinate : occupied)
        static_cast<void>(propagation_->setOccupied(coordinate, true));
    propagation_->update();
    ++propagationUpdateCount_;
    propagationWorkItemCount_ += propagation_->lastUpdateWorkItemCount();
}

ClearanceFieldStats ClearanceFieldCache::stats() const {
    std::lock_guard lock(mutex_);
    const bool propagationEnabled = propagation_ && propagation_->valid();
    std::size_t propagatedVoxelCount{};
    if (propagationEnabled) {
        const Int3 dimensions = propagation_->dimensions();
        propagatedVoxelCount =
            static_cast<std::size_t>(dimensions.x) *
            static_cast<std::size_t>(dimensions.y) *
            static_cast<std::size_t>(dimensions.z);
    }

    return {tiles_.size(), cachedSampleCount_, queryCount_, hitCount_,
            missCount_, invalidationCount_, invalidatedTileCount_,
            propagatedVoxelCount,
            propagationUpdateCount_, propagationWorkItemCount_,
            propagationEnabled};
}

} // namespace beyond_the_stars
