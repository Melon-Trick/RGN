#pragma once

#include <beyond_the_stars/raycast.hpp>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace beyond_the_stars {

enum class SearchAlgorithm { aStar, thetaStar, lazyThetaStar };
enum class Heuristic { euclidean, manhattan };
enum class PathStatus { success, partial, noPath, invalidRequest, budgetExceeded, staleVolume };

struct QueryOptions {
    SearchAlgorithm algorithm{SearchAlgorithm::lazyThetaStar};
    Heuristic heuristic{Heuristic::euclidean};
    float heuristicWeight{1.0F};
    float agentRadius{};
    float fixedTraversalCost{};
    int connectivity{26};
    std::size_t maximumExpandedNodes{250'000};
    bool allowPartial{};
    bool shortcutPath{true};
    std::uint32_t smoothingSubdivisions{};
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

class Pathfinder final {
public:
    [[nodiscard]] PathResult find(const Volume& volume, Vec3 start, Vec3 goal,
                                  const QueryOptions& options = {}) const;
};

void shortcut(Path& path, const Volume& volume, float agentRadius = 0.0F);
void smooth(Path& path, const Volume& volume, std::uint32_t subdivisions,
            float agentRadius = 0.0F);
[[nodiscard]] float pathLength(const Path& path) noexcept;

} // namespace beyond_the_stars
