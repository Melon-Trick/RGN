#pragma once

#include <beyond_the_stars/navigation/configuration/navigation_defaults.h>
#include <beyond_the_stars/navigation/foundation/math_constants.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <atomic>
#include <chrono>
#include <cstddef>
#include <memory>

namespace beyond_the_stars {

class Volume;
class NavigationPathHeuristicCalculator;
class NavigationPathTraversalCostCalculator;
class NavigationQueryFilter;
class NavigationQueryObserver;

/// Global/fine search strategy selected for one query.
enum class SearchAlgorithm {
    /// Conventional graph A* over configured connectivity.
    aStar,
    /// Any-angle Theta* with eager line-of-sight validation.
    thetaStar,
    /// Any-angle Lazy Theta* with deferred line-of-sight validation.
    lazyThetaStar,
    /// Direction-state A* honoring KinematicLimits.
    kinematicAStar
};
/// Built-in admissible distance estimate.
enum class Heuristic {
    /// Straight-line distance; appropriate for 3D/high-connectivity movement.
    euclidean,
    /// Axis-summed distance; appropriate for six-connected grids.
    manhattan
};

/// Search algorithm, connectivity and hard work budget.
struct SearchPolicy {
    /// Fine-search algorithm.
    SearchAlgorithm algorithm{
        static_cast<SearchAlgorithm>(configuration::defaults::pathfinding::search::algorithm - 1)};
    /// Built-in heuristic used when no custom calculator is supplied.
    Heuristic heuristic{
        static_cast<Heuristic>(configuration::defaults::pathfinding::search::heuristic - 1)};
    /// Multiplier applied to the heuristic; 1 preserves ordinary admissible A* behavior.
    float heuristicWeight{configuration::defaults::pathfinding::search::heuristicWeight};
    /// Voxel neighbourhood size: normally 6, 18 or 26.
    int connectivity{configuration::defaults::pathfinding::search::connectivity};
    /// Hard bound on expanded search states before budgetExceeded/partial.
    std::size_t maximumExpandedNodes{
        configuration::defaults::pathfinding::search::maximumExpandedNodes};
    /// Whether the best reached prefix may be returned when the goal is unreachable/budgeted.
    bool allowPartial{configuration::defaults::pathfinding::search::allowPartial};

    /// Validates algorithm-specific numeric ranges and supported connectivity.
    [[nodiscard]] bool valid() const noexcept;
};

/// Agent clearance and per-step traversal-cost preferences.
struct TraversalPolicy {
    /// Hard spherical clearance radius in world units.
    float agentRadius{configuration::defaults::pathfinding::traversal::agentRadius};
    /// Soft desired clearance; values below this may incur clearanceWeight cost.
    float preferredClearance{configuration::defaults::pathfinding::traversal::preferredClearance};
    /// Non-negative weight of the soft clearance penalty.
    float clearanceWeight{configuration::defaults::pathfinding::traversal::clearanceWeight};
    /// Non-negative cost added to each accepted traversal step.
    float fixedTraversalCost{configuration::defaults::pathfinding::traversal::fixedTraversalCost};

    /// Validates finite non-negative distances and costs.
    [[nodiscard]] bool valid() const noexcept;
};

/// Constraint-preserving shortcut, smoothing and corridor extraction options.
struct PostProcessPolicy {
    /// Enables visibility-based removal of unnecessary raw points.
    bool shortcutPath{configuration::defaults::pathfinding::postProcess::shortcutPath};
    /// Number of curve/subdivision passes; zero disables smoothing.
    std::uint32_t smoothingSubdivisions{static_cast<std::uint32_t>(
        configuration::defaults::pathfinding::postProcess::smoothingSubdivisions)};
    /// Relative cost increase tolerated when accepting a processed segment.
    float postProcessCostTolerance{
        configuration::defaults::pathfinding::postProcess::costTolerance};
    /// Corridor sample spacing in world units; zero selects the implementation default.
    float corridorSampleSpacing{
        configuration::defaults::pathfinding::postProcess::corridorSampleSpacing};

    /// Validates finite non-negative processing parameters.
    [[nodiscard]] bool valid() const noexcept;
};

/// Speed envelope derived from path curvature.
struct TrajectoryPolicy {
    /// Maximum recommended linear speed.
    float maximumSpeed{configuration::defaults::pathfinding::trajectory::maximumSpeed};
    /// Maximum lateral acceleration used to reduce speed in curves.
    float maximumLateralAcceleration{
        configuration::defaults::pathfinding::trajectory::maximumLateralAcceleration};

    /// Validates positive finite motion limits.
    [[nodiscard]] bool valid() const noexcept;
};

/// Coarse-to-fine hierarchy guidance and fallback budget.
struct HierarchyPolicy {
    /// Enables coarse hierarchy guidance for sufficiently long requests.
    bool enabled{configuration::defaults::pathfinding::hierarchy::enabled};
    /// Minimum voxel-space separation before hierarchy guidance is attempted.
    std::size_t minimumDistanceVoxels{
        configuration::defaults::pathfinding::hierarchy::minimumDistanceVoxels};
    /// Hard expansion budget for the coarse search.
    std::size_t maximumExpandedNodes{
        configuration::defaults::pathfinding::hierarchy::maximumExpandedNodes};

    /// Validates nonzero hierarchy thresholds when enabled.
    [[nodiscard]] bool valid() const noexcept;
};

/// Heading, turning, pitch and reverse constraints for kinematic A*.
struct KinematicLimits {
    /// Initial unit travel direction at the query start.
    Vec3 initialDirection{1.0F, 0.0F, 0.0F};
    /// Minimum geometric turn radius; zero disables this bound.
    float minimumTurningRadius{
        configuration::defaults::pathfinding::kinematic::minimumTurningRadius};
    /// Maximum heading change allowed for one expanded step.
    float maximumTurnRadiansPerStep{
        configuration::defaults::pathfinding::kinematic::maximumTurnRadiansPerStep};
    /// Maximum absolute pitch from the host horizontal convention.
    float maximumPitchRadians{configuration::defaults::pathfinding::kinematic::maximumPitchRadians};
    /// Cost multiplier for vertical displacement relative to horizontal displacement.
    float verticalMovementCostMultiplier{
        configuration::defaults::pathfinding::kinematic::verticalMovementCostMultiplier};
    /// Enables reverse-motion states.
    bool allowReverse{configuration::defaults::pathfinding::kinematic::allowReverse};
    /// Additional non-negative cost multiplier applied to reverse travel.
    float reverseCostMultiplier{
        configuration::defaults::pathfinding::kinematic::reverseCostMultiplier};
    /// Requires final facing to satisfy goalDirection/tolerance.
    bool requireGoalDirection{
        configuration::defaults::pathfinding::kinematic::requireGoalDirection};
    /// Desired final unit direction when requireGoalDirection is enabled.
    Vec3 goalDirection{1.0F, 0.0F, 0.0F};
    /// Maximum angular difference from goalDirection in radians.
    float goalDirectionToleranceRadians{
        configuration::defaults::pathfinding::kinematic::goalDirectionToleranceRadians};

    /// Validates finite directions, angular ranges and cost multipliers.
    [[nodiscard]] bool valid() const noexcept;
};

/// Cooperative cancellation, deadline and optional per-query observation hooks.
struct QueryControl {
    /// Caller-owned flag polled by the search; true requests cooperative cancellation.
    std::shared_ptr<const std::atomic_bool> cancellationFlag;
    /// Runtime-owned flag composed with the caller flag by schedulers and navigation services.
    ///
    /// Keeping the two sources separate prevents an owning runtime from silently replacing the
    /// cancellation contract supplied by its caller.
    std::shared_ptr<const std::atomic_bool> runtimeCancellationFlag;
    /// Absolute monotonic deadline; max() disables deadline cancellation.
    std::chrono::steady_clock::time_point deadline{std::chrono::steady_clock::time_point::max()};
    /// Optional observer receiving bounded query diagnostics; may be called on worker threads.
    std::shared_ptr<NavigationQueryObserver> observer;

    [[nodiscard]] bool cancellationRequested() const noexcept {
        return (cancellationFlag && cancellationFlag->load(std::memory_order_relaxed))
               || (runtimeCancellationFlag
                   && runtimeCancellationFlag->load(std::memory_order_relaxed));
    }
};

/// Immutable custom policy implementations compiled/selected by registries.
struct QueryPolicySet {
    /// Optional heuristic override; null selects SearchPolicy::heuristic.
    std::shared_ptr<const NavigationPathHeuristicCalculator> heuristicCalculator;
    /// Optional traversal-cost override augmenting/replacing built-in costs.
    std::shared_ptr<const NavigationPathTraversalCostCalculator> traversalCostCalculator;
    /// Optional predicate that may reject nodes/transitions.
    std::shared_ptr<const NavigationQueryFilter> queryFilter;
};

/// Complete value-semantic configuration for one navigation query.
struct QueryOptions {
    /// Global search and budget settings.
    SearchPolicy search;
    /// Hard/soft clearance and step costs.
    TraversalPolicy traversal;
    /// Path shortcut/smoothing/corridor generation.
    PostProcessPolicy postProcessing;
    /// Curvature-derived speed recommendations.
    TrajectoryPolicy trajectory;
    /// Coarse hierarchy guidance.
    HierarchyPolicy hierarchy;
    /// Direction-state constraints used by kinematic A*.
    KinematicLimits kinematic;
    /// Cancellation, deadline and observation state.
    QueryControl execution;
    /// Optional application/plugin policies.
    QueryPolicySet policies;

    /// Validates every numeric policy. Shared pointers may be null.
    [[nodiscard]] bool valid() const noexcept;
};

} // namespace beyond_the_stars
