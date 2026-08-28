#include <BeyondTheStars/Navigation/Pathfinding/Core/QueryOptions.h>

#include <cmath>

namespace beyond_the_stars {
namespace {

constexpr float pi = 3.14159265358979323846F;
constexpr float halfPi = 1.57079632679489661923F;

} // namespace

bool PathSearchSettings::valid() const noexcept {
    const bool knownAlgorithm =
        algorithm == SearchAlgorithm::aStar ||
        algorithm == SearchAlgorithm::thetaStar ||
        algorithm == SearchAlgorithm::lazyThetaStar ||
        algorithm == SearchAlgorithm::kinematicAStar;
    const bool knownHeuristic =
        heuristic == Heuristic::euclidean ||
        heuristic == Heuristic::manhattan;
    return knownAlgorithm && knownHeuristic &&
           std::isfinite(heuristicWeight) && heuristicWeight >= 0.0F &&
           (connectivity == 6 || connectivity == 18 || connectivity == 26) &&
           maximumExpandedNodes > 0;
}

bool PathTraversalSettings::valid() const noexcept {
    return std::isfinite(agentRadius) && agentRadius >= 0.0F &&
           std::isfinite(preferredClearance) && preferredClearance >= 0.0F &&
           std::isfinite(clearanceWeight) && clearanceWeight >= 0.0F &&
           std::isfinite(fixedTraversalCost) && fixedTraversalCost >= 0.0F;
}

bool PathPostProcessingSettings::valid() const noexcept {
    return std::isfinite(postProcessCostTolerance) &&
               postProcessCostTolerance >= 0.0F &&
           std::isfinite(corridorSampleSpacing) && corridorSampleSpacing >= 0.0F;
}

bool PathTrajectorySettings::valid() const noexcept {
    return std::isfinite(maximumSpeed) && maximumSpeed > 0.0F &&
           std::isfinite(maximumLateralAcceleration) &&
               maximumLateralAcceleration > 0.0F;
}

bool PathHierarchySettings::valid() const noexcept {
    return !enabled ||
           (minimumDistanceVoxels > 0 && maximumExpandedNodes > 0);
}

bool KinematicSearchSettings::valid() const noexcept {
    return initialDirection.finite() &&
           initialDirection.lengthSquared() > 1.0e-8F &&
           std::isfinite(minimumTurningRadius) &&
           minimumTurningRadius >= 0.0F &&
           std::isfinite(maximumTurnRadiansPerStep) &&
           maximumTurnRadiansPerStep >= 0.0F &&
           maximumTurnRadiansPerStep <= pi &&
           std::isfinite(maximumPitchRadians) &&
           maximumPitchRadians >= 0.0F && maximumPitchRadians <= halfPi &&
           std::isfinite(verticalMovementCostMultiplier) &&
           verticalMovementCostMultiplier >= 1.0F &&
           std::isfinite(reverseCostMultiplier) &&
           reverseCostMultiplier >= 1.0F &&
           goalDirection.finite() &&
           goalDirection.lengthSquared() > 1.0e-8F &&
           std::isfinite(goalDirectionToleranceRadians) &&
           goalDirectionToleranceRadians >= 0.0F &&
           goalDirectionToleranceRadians <= pi;
}

bool QueryOptions::valid() const noexcept {
    return search.valid() && traversal.valid() && postProcessing.valid() &&
           trajectory.valid() && hierarchy.valid() && kinematic.valid();
}

} // namespace beyond_the_stars
