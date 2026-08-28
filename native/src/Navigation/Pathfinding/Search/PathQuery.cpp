#include <BeyondTheStars/Navigation/Pathfinding/Search/PathQuery.h>

#include <cmath>

namespace beyond_the_stars::pathfinding_detail {

bool validPathQuery(
    Vec3 start, Vec3 goal, const QueryOptions& options) noexcept {
    return start.finite() && goal.finite() &&
           options.maximumExpandedNodes > 0 &&
           options.heuristicWeight >= 0.0F &&
           std::isfinite(options.heuristicWeight) &&
           options.agentRadius >= 0.0F &&
           std::isfinite(options.agentRadius) &&
           options.preferredClearance >= 0.0F &&
           std::isfinite(options.preferredClearance) &&
           options.clearanceWeight >= 0.0F &&
           std::isfinite(options.clearanceWeight) &&
           options.fixedTraversalCost >= 0.0F &&
           std::isfinite(options.fixedTraversalCost) &&
           options.postProcessCostTolerance >= 0.0F &&
           std::isfinite(options.postProcessCostTolerance) &&
           options.corridorSampleSpacing >= 0.0F &&
           std::isfinite(options.corridorSampleSpacing) &&
           options.trajectoryMaximumSpeed > 0.0F &&
           std::isfinite(options.trajectoryMaximumSpeed) &&
           options.trajectoryMaximumLateralAcceleration > 0.0F &&
           std::isfinite(options.trajectoryMaximumLateralAcceleration) &&
           options.initialDirection.finite() &&
           options.initialDirection.lengthSquared() > 1.0e-8F &&
           options.minimumTurningRadius >= 0.0F &&
           std::isfinite(options.minimumTurningRadius) &&
           options.maximumKinematicTurnRadiansPerStep >= 0.0F &&
           options.maximumKinematicTurnRadiansPerStep <=
               3.14159265358979323846F &&
           std::isfinite(options.maximumKinematicTurnRadiansPerStep) &&
           options.maximumPitchRadians >= 0.0F &&
           options.maximumPitchRadians <= 1.57079632679489661923F &&
           std::isfinite(options.maximumPitchRadians) &&
           options.verticalMovementCostMultiplier >= 1.0F &&
           std::isfinite(options.verticalMovementCostMultiplier) &&
           options.reverseCostMultiplier >= 1.0F &&
           std::isfinite(options.reverseCostMultiplier) &&
           options.goalDirection.finite() &&
           options.goalDirection.lengthSquared() > 1.0e-8F &&
           options.goalDirectionToleranceRadians >= 0.0F &&
           options.goalDirectionToleranceRadians <=
               3.14159265358979323846F &&
           std::isfinite(options.goalDirectionToleranceRadians) &&
           (!options.useHierarchy ||
            (options.hierarchicalMinimumDistanceVoxels > 0 &&
             options.maximumHierarchyExpandedNodes > 0)) &&
           (options.connectivity == 6 || options.connectivity == 18 ||
            options.connectivity == 26) &&
           (options.heuristic == Heuristic::euclidean ||
            options.heuristic == Heuristic::manhattan);
}

std::optional<PathResult> queryInterruption(
    const QueryOptions& options) {
    if (options.cancellationFlag && options.cancellationFlag->load())
        return PathResult{
            PathStatus::cancelled, {}, "path query cancelled"};
    if (std::chrono::steady_clock::now() >= options.deadline)
        return PathResult{
            PathStatus::timedOut, {}, "path query deadline exceeded"};
    return std::nullopt;
}

} // namespace beyond_the_stars::pathfinding_detail
