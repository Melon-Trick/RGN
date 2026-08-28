#include <BeyondTheStars/Navigation/NavigationSettings.h>

#include <cmath>

namespace beyond_the_stars {

bool NavigationSettings::valid() const noexcept {
    return std::isfinite(build.voxelSize) && build.voxelSize > 0.0F &&
           std::isfinite(build.obstaclePadding) && build.obstaclePadding >= 0.0F &&
           build.maximumVoxelCount > 0 && serialization.maximumVoxelCount > 0 &&
           (build.maximumPropagatedDistanceFieldVoxelCount == 0 ||
            (std::isfinite(build.maximumPropagatedDistance) &&
             build.maximumPropagatedDistance > 0.0F)) &&
           serialization.maximumOccupiedVoxelCount > 0 && maximumRegions > 0 &&
           std::isfinite(chunkAdjacencyThreshold) && chunkAdjacencyThreshold >= 0.0F &&
           std::isfinite(maximumVolumePartitionSize) && maximumVolumePartitionSize > 0.0F &&
           maximumSubVolumesPerAxis > 0 && maximumSubVolumesPerAxis <= 64 &&
           maximumParallelVolumeBuilds > 0;
}

} // namespace beyond_the_stars
