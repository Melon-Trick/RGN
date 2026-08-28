#pragma once

// Transitional data names. The redundant Volume facade has been removed.
#include <BeyondTheStars/Navigation/Volume/VolumeBuilder.h>

#include <cstdint>
#include <string>

namespace beyond_the_stars {

struct NavigationVolumeNavigationDataSettings {
    BuildSettings generation{};
    std::string debugLabel;
    std::int32_t debugVolumeIndex{-1};
};

using NavigationVolumeNavigationData = VolumePartition;
using PartitionedGenerationResult = PartitionedVolumeBuildResult;

} // namespace beyond_the_stars
