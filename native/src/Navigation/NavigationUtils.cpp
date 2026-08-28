#include <BeyondTheStars/Navigation/NavigationUtils.h>

#include <BeyondTheStars/Navigation/NavigationDataChunk.h>

#include <SpatialIndex.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <unordered_set>
#include <utility>
#include <vector>

namespace beyond_the_stars {
namespace {

bool rangesOverlap(float firstMin, float firstMax, float secondMin, float secondMax) noexcept {
    return firstMax >= secondMin && secondMax >= firstMin;
}

bool oppositeFacesOverlap(const NavigationEdgeVoxel& first, const Aabb& firstBounds,
                          const NavigationEdgeVoxel& second, const Aabb& secondBounds,
                          float maximumGap) noexcept {
    const auto connected = [&](BoundaryFace firstFace, BoundaryFace secondFace, float gap,
                               bool firstOverlap, bool secondOverlap) {
        return first.on(firstFace) && second.on(secondFace) && gap <= maximumGap &&
               firstOverlap && secondOverlap;
    };
    return connected(BoundaryFace::maximumX, BoundaryFace::minimumX,
                     std::abs(firstBounds.max.x - secondBounds.min.x),
                     rangesOverlap(firstBounds.min.y, firstBounds.max.y,
                                   secondBounds.min.y, secondBounds.max.y),
                     rangesOverlap(firstBounds.min.z, firstBounds.max.z,
                                   secondBounds.min.z, secondBounds.max.z)) ||
           connected(BoundaryFace::minimumX, BoundaryFace::maximumX,
                     std::abs(firstBounds.min.x - secondBounds.max.x),
                     rangesOverlap(firstBounds.min.y, firstBounds.max.y,
                                   secondBounds.min.y, secondBounds.max.y),
                     rangesOverlap(firstBounds.min.z, firstBounds.max.z,
                                   secondBounds.min.z, secondBounds.max.z)) ||
           connected(BoundaryFace::maximumY, BoundaryFace::minimumY,
                     std::abs(firstBounds.max.y - secondBounds.min.y),
                     rangesOverlap(firstBounds.min.x, firstBounds.max.x,
                                   secondBounds.min.x, secondBounds.max.x),
                     rangesOverlap(firstBounds.min.z, firstBounds.max.z,
                                   secondBounds.min.z, secondBounds.max.z)) ||
           connected(BoundaryFace::minimumY, BoundaryFace::maximumY,
                     std::abs(firstBounds.min.y - secondBounds.max.y),
                     rangesOverlap(firstBounds.min.x, firstBounds.max.x,
                                   secondBounds.min.x, secondBounds.max.x),
                     rangesOverlap(firstBounds.min.z, firstBounds.max.z,
                                   secondBounds.min.z, secondBounds.max.z)) ||
           connected(BoundaryFace::maximumZ, BoundaryFace::minimumZ,
                     std::abs(firstBounds.max.z - secondBounds.min.z),
                     rangesOverlap(firstBounds.min.x, firstBounds.max.x,
                                   secondBounds.min.x, secondBounds.max.x),
                     rangesOverlap(firstBounds.min.y, firstBounds.max.y,
                                   secondBounds.min.y, secondBounds.max.y)) ||
           connected(BoundaryFace::minimumZ, BoundaryFace::maximumZ,
                     std::abs(firstBounds.min.z - secondBounds.max.z),
                     rangesOverlap(firstBounds.min.x, firstBounds.max.x,
                                   secondBounds.min.x, secondBounds.max.x),
                     rangesOverlap(firstBounds.min.y, firstBounds.max.y,
                                   secondBounds.min.y, secondBounds.max.y));
}

} // namespace

SpatialCode spatialEncode(Int3 coordinate) noexcept {
    if (coordinate.x < 0 || coordinate.y < 0 || coordinate.z < 0) return 0;
    return static_cast<SpatialCode>(morton3D_64_encode(
        static_cast<std::uint_fast32_t>(coordinate.x),
        static_cast<std::uint_fast32_t>(coordinate.y),
        static_cast<std::uint_fast32_t>(coordinate.z)));
}

Int3 spatialDecode(SpatialCode code) noexcept {
    std::uint_fast32_t x{};
    std::uint_fast32_t y{};
    std::uint_fast32_t z{};
    morton3D_64_decode(code, x, y, z);
    return {static_cast<std::int32_t>(x), static_cast<std::int32_t>(y),
            static_cast<std::int32_t>(z)};
}

Vec3 subNodeOffset(std::uint8_t subNodeIndex, float nodeExtent) noexcept {
    const Int3 coordinate = spatialDecode(static_cast<SpatialCode>(subNodeIndex & 0x07U));
    return {(static_cast<float>(coordinate.x) - 0.5F) * nodeExtent,
            (static_cast<float>(coordinate.y) - 0.5F) * nodeExtent,
            (static_cast<float>(coordinate.z) - 0.5F) * nodeExtent};
}

std::optional<RayBoxIntersection> rayBoxIntersection(
    const Aabb& box, Vec3 rayOrigin, Vec3 rayDirection, float rayLength) noexcept {
    if (!box.valid() || !rayOrigin.finite() || !rayDirection.finite() ||
        !std::isfinite(rayLength) || rayLength < 0.0F) return std::nullopt;
    const float directionLength = rayDirection.length();
    if (!std::isfinite(directionLength) || directionLength <= 1.0e-8F) return std::nullopt;
    rayDirection /= directionLength;
    float entry = 0.0F;
    float exit = rayLength;
    const std::array<float, 3> origin{rayOrigin.x, rayOrigin.y, rayOrigin.z};
    const std::array<float, 3> direction{rayDirection.x, rayDirection.y, rayDirection.z};
    const std::array<float, 3> minimum{box.min.x, box.min.y, box.min.z};
    const std::array<float, 3> maximum{box.max.x, box.max.y, box.max.z};
    for (std::size_t axis = 0; axis < 3; ++axis) {
        if (std::abs(direction[axis]) <= 1.0e-8F) {
            if (origin[axis] < minimum[axis] || origin[axis] > maximum[axis])
                return std::nullopt;
            continue;
        }
        const float inverse = 1.0F / direction[axis];
        float first = (minimum[axis] - origin[axis]) * inverse;
        float second = (maximum[axis] - origin[axis]) * inverse;
        if (first > second) std::swap(first, second);
        entry = std::max(entry, first);
        exit = std::min(exit, second);
        if (entry > exit) return std::nullopt;
    }
    return RayBoxIntersection{entry, exit};
}

float boxDistance(const Aabb& first, const Aabb& second) noexcept {
    const float x = std::max({first.min.x - second.max.x, second.min.x - first.max.x, 0.0F});
    const float y = std::max({first.min.y - second.max.y, second.min.y - first.max.y, 0.0F});
    const float z = std::max({first.min.z - second.max.z, second.min.z - first.max.z, 0.0F});
    return std::sqrt(x * x + y * y + z * z);
}

bool identifyBoundaryVoxels(
    NavigationDataChunk& chunk, std::size_t maximumBoundaryVoxels) {
    if (maximumBoundaryVoxels == 0) return false;
    std::vector<NavigationEdgeVoxel> result;
    const auto& volumes = chunk.navigationData();
    for (std::size_t volumeIndex = 0; volumeIndex < volumes.size(); ++volumeIndex) {
        const auto& volume = volumes[volumeIndex];
        if (!volume) return false;
        const float epsilon = std::max(volume->voxelSize() * 1.0e-4F, 1.0e-6F);
        const Vec3 inset{epsilon, epsilon, epsilon};
        const auto first = volume->worldToVoxel(volume->volumeBounds().min + inset);
        const auto last = volume->worldToVoxel(volume->volumeBounds().max - inset);
        if (!first || !last) return false;
        for (std::int32_t z = first->z; z <= last->z; ++z) {
            for (std::int32_t y = first->y; y <= last->y; ++y) {
                for (std::int32_t x = first->x; x <= last->x; ++x) {
                    std::uint8_t faces{};
                    if (x == first->x) faces |= boundaryFaceBit(BoundaryFace::minimumX);
                    if (x == last->x) faces |= boundaryFaceBit(BoundaryFace::maximumX);
                    if (y == first->y) faces |= boundaryFaceBit(BoundaryFace::minimumY);
                    if (y == last->y) faces |= boundaryFaceBit(BoundaryFace::maximumY);
                    if (z == first->z) faces |= boundaryFaceBit(BoundaryFace::minimumZ);
                    if (z == last->z) faces |= boundaryFaceBit(BoundaryFace::maximumZ);
                    if (faces == 0) continue;
                    const Int3 coordinate{x, y, z};
                    if (!volume->traversable(coordinate)) continue;
                    if (result.size() == maximumBoundaryVoxels) return false;
                    result.push_back({spatialEncode(coordinate), volumeIndex, 0, {}, true, faces});
                }
            }
        }
    }
    return chunk.setBoundaryVoxels(std::move(result));
}

bool areChunksAdjacent(
    const NavigationDataChunk& first, const NavigationDataChunk& second, float threshold) noexcept {
    if (!std::isfinite(threshold) || threshold < 0.0F) return false;
    const auto firstBounds = first.bounds();
    const auto secondBounds = second.bounds();
    return firstBounds && secondBounds && boxDistance(*firstBounds, *secondBounds) <= threshold;
}

bool buildAdjacencyBetweenChunks(
    NavigationDataChunk& first, NavigationDataChunk& second, float maximumGap,
    std::size_t maximumNeighboursPerVoxel) {
    if (!std::isfinite(maximumGap) || maximumGap < 0.0F ||
        maximumNeighboursPerVoxel == 0 || !areChunksAdjacent(first, second, maximumGap))
        return false;
    auto firstEdges = first.boundaryVoxels();
    auto secondEdges = second.boundaryVoxels();
    const auto& firstVolumes = first.navigationData();
    const auto& secondVolumes = second.navigationData();
    if (firstEdges.empty() || secondEdges.empty()) return false;

    const auto connect = [&](auto& sources, const auto& sourceVolumes,
                             const auto& targets, const auto& targetVolumes) {
        for (auto& source : sources) {
            if (source.volumeIndex >= sourceVolumes.size()) return false;
            const auto& sourceVolume = sourceVolumes[source.volumeIndex];
            const Aabb sourceBounds = sourceVolume->voxelBounds(spatialDecode(source.spatialCode));
            std::vector<std::pair<float, NavigationEdgeVoxel::AdjacentVoxel>> candidates;
            for (const auto& target : targets) {
                if (target.volumeIndex >= targetVolumes.size()) return false;
                const auto& targetVolume = targetVolumes[target.volumeIndex];
                const Aabb targetBounds = targetVolume->voxelBounds(spatialDecode(target.spatialCode));
                if (!oppositeFacesOverlap(source, sourceBounds, target, targetBounds, maximumGap))
                    continue;
                candidates.push_back({boxDistance(sourceBounds, targetBounds),
                                      {targetVolume->id(), target.spatialCode}});
            }
            std::sort(candidates.begin(), candidates.end(), [](const auto& lhs, const auto& rhs) {
                if (lhs.first != rhs.first) return lhs.first < rhs.first;
                if (lhs.second.volume != rhs.second.volume)
                    return lhs.second.volume < rhs.second.volume;
                return lhs.second.spatialCode < rhs.second.spatialCode;
            });
            if (candidates.size() > maximumNeighboursPerVoxel)
                candidates.resize(maximumNeighboursPerVoxel);
            source.adjacentChunkVoxels.clear();
            for (const auto& candidate : candidates)
                source.adjacentChunkVoxels.push_back(candidate.second);
        }
        return true;
    };
    if (!connect(firstEdges, firstVolumes, secondEdges, secondVolumes) ||
        !connect(secondEdges, secondVolumes, firstEdges, firstVolumes)) return false;
    return first.setBoundaryVoxels(std::move(firstEdges)) &&
           second.setBoundaryVoxels(std::move(secondEdges));
}

} // namespace beyond_the_stars
