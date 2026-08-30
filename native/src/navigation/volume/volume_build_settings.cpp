#include <beyond_the_stars/navigation/volume/volume_build_settings.h>

#include <cmath>

namespace beyond_the_stars {

bool PartitionedVolumeBuildSettings::valid() const noexcept {
    return std::isfinite(volume.voxelSize) && volume.voxelSize > 0.0F
           && std::isfinite(volume.obstaclePadding) && volume.obstaclePadding >= 0.0F
           && volume.maximumVoxelCount > 0 && archive.maximumVoxelCount > 0
           && (volume.maximumPropagatedDistanceFieldVoxelCount == 0
               || (std::isfinite(volume.maximumPropagatedDistance)
                   && volume.maximumPropagatedDistance > 0.0F))
           && archive.maximumOccupiedVoxelCount > 0 && maximumRegions > 0
           && std::isfinite(chunkAdjacencyThreshold) && chunkAdjacencyThreshold >= 0.0F
           && std::isfinite(maximumVolumePartitionSize) && maximumVolumePartitionSize > 0.0F
           && maximumSubVolumesPerAxis > 0 && maximumSubVolumesPerAxis <= 64
           && maximumParallelVolumeBuilds > 0;
}

} // namespace beyond_the_stars
