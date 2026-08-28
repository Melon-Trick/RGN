#include <BeyondTheStars/Navigation/ClearanceField.h>

#include <algorithm>
#include <cmath>

namespace beyond_the_stars {
namespace {

bool intervalsOverlap(
    std::int64_t firstMinimum, std::int64_t firstMaximum,
    std::int64_t secondMinimum, std::int64_t secondMaximum) noexcept {
    return firstMaximum >= secondMinimum && secondMaximum >= firstMinimum;
}

} // namespace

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

ClearanceFieldStats ClearanceFieldCache::stats() const {
    std::lock_guard lock(mutex_);
    return {tiles_.size(), cachedSampleCount_, queryCount_, hitCount_,
            missCount_, invalidationCount_, invalidatedTileCount_};
}

} // namespace beyond_the_stars
