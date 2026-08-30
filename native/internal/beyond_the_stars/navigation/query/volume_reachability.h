#pragma once

#include <beyond_the_stars/navigation/volume/volume.h>

#include <cstddef>
#include <span>
#include <vector>

namespace beyond_the_stars::detail {

class VolumeTraversalQuery;

struct VolumeReachabilityAnalysis {
    ReachabilityPruneStatus status{ReachabilityPruneStatus::invalidRequest};
    std::size_t reachableVoxelCount{};
    std::vector<Int3> prunedCoordinates;
};

class VolumeReachability final {
public:
    [[nodiscard]] static VolumeReachabilityAnalysis analyze(std::span<const Vec3> seeds,
                                                            float agentRadius,
                                                            std::size_t maximumVisitedVoxels,
                                                            const VolumeTraversalQuery& query);
};

} // namespace beyond_the_stars::detail
