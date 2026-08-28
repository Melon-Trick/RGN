#pragma once

#include <BeyondTheStars/Navigation/NavigationData.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace beyond_the_stars {

class NavigationPathHeuristicCalculator;
class NavigationPathTraversalCostCalculator;
class NavigationQueryFilter;

enum class SearchAlgorithm { aStar, thetaStar, lazyThetaStar };
enum class Heuristic { euclidean, manhattan };
enum class PathStatus { success, partial, noPath, invalidRequest, budgetExceeded, staleVolume };

struct QueryOptions {
    SearchAlgorithm algorithm{SearchAlgorithm::lazyThetaStar};
    Heuristic heuristic{Heuristic::euclidean};
    float heuristicWeight{1.0F};
    float agentRadius{};
    float preferredClearance{};
    float clearanceWeight{};
    float fixedTraversalCost{};
    int connectivity{26};
    std::size_t maximumExpandedNodes{250'000};
    bool allowPartial{};
    bool shortcutPath{true};
    std::uint32_t smoothingSubdivisions{};
    bool useHierarchy{true};
    std::size_t hierarchicalMinimumDistanceVoxels{32};
    std::size_t maximumHierarchyExpandedNodes{50'000};
    std::shared_ptr<const NavigationPathHeuristicCalculator> heuristicCalculator;
    std::shared_ptr<const NavigationPathTraversalCostCalculator> traversalCostCalculator;
    std::shared_ptr<const NavigationQueryFilter> queryFilter;
};

struct PathPoint {
    Vec3 position{};
    VolumeId volume{};
    Int3 voxel{};
};

struct Path {
    std::vector<PathPoint> points;
    float cost{};
    std::size_t expandedNodes{};
    std::size_t lineOfSightChecks{};
    std::uint64_t volumeRevision{};
    LayerIndex hierarchyLayer{NodeAddress::invalidLayer};
    std::size_t hierarchyExpandedNodes{};
    bool hierarchyFallback{};
    float length{};
    float minimumClearance{};
    [[nodiscard]] bool empty() const noexcept { return points.empty(); }
};

struct PathResult {
    PathStatus status{PathStatus::invalidRequest};
    Path path;
    std::string message;
    [[nodiscard]] explicit operator bool() const noexcept {
        return status == PathStatus::success || status == PathStatus::partial;
    }
};

} // namespace beyond_the_stars
