#pragma once

#include <BeyondTheStars/Navigation/Volume/Volume.h>

#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace beyond_the_stars {

class NavigationPathHeuristicCalculator;
class NavigationPathTraversalCostCalculator;
class NavigationQueryFilter;
class NavigationQueryObserver;

enum class SearchAlgorithm { aStar, thetaStar, lazyThetaStar, kinematicAStar };
enum class Heuristic { euclidean, manhattan };
enum class PathStatus {
    success,
    partial,
    noPath,
    invalidRequest,
    budgetExceeded,
    staleVolume,
    cancelled,
    timedOut,
};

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
    float postProcessCostTolerance{0.05F};
    float corridorSampleSpacing{};
    float trajectoryMaximumSpeed{1.0F};
    float trajectoryMaximumLateralAcceleration{1.0F};
    bool useHierarchy{true};
    std::size_t hierarchicalMinimumDistanceVoxels{32};
    std::size_t maximumHierarchyExpandedNodes{50'000};
    Vec3 initialDirection{1.0F, 0.0F, 0.0F};
    float minimumTurningRadius{};
    float maximumKinematicTurnRadiansPerStep{3.14159265358979323846F};
    float maximumPitchRadians{1.57079632679489661923F};
    float verticalMovementCostMultiplier{1.0F};
    bool allowReverse{};
    float reverseCostMultiplier{2.0F};
    bool requireGoalDirection{};
    Vec3 goalDirection{1.0F, 0.0F, 0.0F};
    float goalDirectionToleranceRadians{0.17453292519943295F};
    std::shared_ptr<const std::atomic_bool> cancellationFlag;
    std::chrono::steady_clock::time_point deadline{
        std::chrono::steady_clock::time_point::max()};
    std::shared_ptr<const NavigationPathHeuristicCalculator> heuristicCalculator;
    std::shared_ptr<const NavigationPathTraversalCostCalculator> traversalCostCalculator;
    std::shared_ptr<const NavigationQueryFilter> queryFilter;
    std::shared_ptr<NavigationQueryObserver> observer;
};

struct PathPoint {
    Vec3 position{};
    VolumeId volume{};
    Int3 voxel{};
    Vec3 direction{};
    Vec3 facingDirection{};
    float clearance{};
    float curvature{};
    float recommendedSpeed{};
};

struct NavigationPathCorridorSample {
    Vec3 center{};
    Int3 voxel{};
    float availableRadius{};
    VolumeId volume{};
};

struct PathVolumeRevision {
    VolumeId volume{};
    std::uint64_t revision{};

    constexpr bool operator==(const PathVolumeRevision&) const noexcept = default;
};

struct NavigationPathPostProcessStats {
    std::size_t rawPointCount{};
    std::size_t finalPointCount{};
    std::size_t shortcutAttempts{};
    std::size_t acceptedShortcuts{};
    std::size_t smoothingAttempts{};
    std::size_t acceptedSmoothSegments{};
    std::size_t validationSamples{};
    bool revertedToRawPath{};
};

struct Path {
    std::vector<PathPoint> points;
    std::vector<NavigationPathCorridorSample> corridor;
    std::vector<PathVolumeRevision> volumeRevisions;
    NavigationPathPostProcessStats postProcess{};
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
