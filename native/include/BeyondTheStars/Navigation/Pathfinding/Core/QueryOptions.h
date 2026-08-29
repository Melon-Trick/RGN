#pragma once

#include <BeyondTheStars/Navigation/Foundation/NavigationTypes.h>

#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <memory>

namespace beyond_the_stars {

class Volume;
class NavigationPathHeuristicCalculator;
class NavigationPathTraversalCostCalculator;
class NavigationQueryFilter;
class NavigationQueryObserver;

enum class SearchAlgorithm { aStar, thetaStar, lazyThetaStar, kinematicAStar };
enum class Heuristic { euclidean, manhattan };

struct PathSearchSettings {
    SearchAlgorithm algorithm{SearchAlgorithm::lazyThetaStar};
    Heuristic heuristic{Heuristic::euclidean};
    float heuristicWeight{1.0F};
    int connectivity{26};
    std::size_t maximumExpandedNodes{250'000};
    bool allowPartial{};

    [[nodiscard]] bool valid() const noexcept;
};

struct PathTraversalSettings {
    float agentRadius{};
    float preferredClearance{};
    float clearanceWeight{};
    float fixedTraversalCost{};

    [[nodiscard]] bool valid() const noexcept;
};

struct PathPostProcessingSettings {
    bool shortcutPath{true};
    std::uint32_t smoothingSubdivisions{};
    float postProcessCostTolerance{0.05F};
    float corridorSampleSpacing{};

    [[nodiscard]] bool valid() const noexcept;
};

struct PathTrajectorySettings {
    float maximumSpeed{1.0F};
    float maximumLateralAcceleration{1.0F};

    [[nodiscard]] bool valid() const noexcept;
};

struct PathHierarchySettings {
    bool enabled{true};
    std::size_t minimumDistanceVoxels{32};
    std::size_t maximumExpandedNodes{50'000};

    [[nodiscard]] bool valid() const noexcept;
};

struct KinematicSearchSettings {
    Vec3 initialDirection{1.0F, 0.0F, 0.0F};
    float minimumTurningRadius{};
    float maximumTurnRadiansPerStep{3.14159265358979323846F};
    float maximumPitchRadians{1.57079632679489661923F};
    float verticalMovementCostMultiplier{1.0F};
    bool allowReverse{};
    float reverseCostMultiplier{2.0F};
    bool requireGoalDirection{};
    Vec3 goalDirection{1.0F, 0.0F, 0.0F};
    float goalDirectionToleranceRadians{0.17453292519943295F};

    [[nodiscard]] bool valid() const noexcept;
};

struct PathQueryExecutionSettings {
    std::shared_ptr<const std::atomic_bool> cancellationFlag;
    std::chrono::steady_clock::time_point deadline{
        std::chrono::steady_clock::time_point::max()};
    std::shared_ptr<NavigationQueryObserver> observer;
};

struct PathQueryPolicies {
    std::shared_ptr<const NavigationPathHeuristicCalculator> heuristicCalculator;
    std::shared_ptr<const NavigationPathTraversalCostCalculator>
        traversalCostCalculator;
    std::shared_ptr<const NavigationQueryFilter> queryFilter;
};

struct QueryOptions {
    PathSearchSettings search;
    PathTraversalSettings traversal;
    PathPostProcessingSettings postProcessing;
    PathTrajectorySettings trajectory;
    PathHierarchySettings hierarchy;
    KinematicSearchSettings kinematic;
    PathQueryExecutionSettings execution;
    PathQueryPolicies policies;

    [[nodiscard]] bool valid() const noexcept;
};

} // namespace beyond_the_stars
