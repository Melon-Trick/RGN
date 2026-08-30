#pragma once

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
    SearchAlgorithm algorithm{SearchAlgorithm::lazyThetaStar};
    /// Built-in heuristic used when no custom calculator is supplied.
    Heuristic heuristic{Heuristic::euclidean};
    /// Multiplier applied to the heuristic; 1 preserves ordinary admissible A* behavior.
    float heuristicWeight{1.0F};
    /// Voxel neighbourhood size: normally 6, 18 or 26.
    int connectivity{26};
    /// Hard bound on expanded search states before budgetExceeded/partial.
    std::size_t maximumExpandedNodes{250'000};
    /// Whether the best reached prefix may be returned when the goal is unreachable/budgeted.
    bool allowPartial{};

    /// Validates algorithm-specific numeric ranges and supported connectivity.
    [[nodiscard]] bool valid() const noexcept;
};

/// Agent clearance and per-step traversal-cost preferences.
struct TraversalPolicy {
    /// Hard spherical clearance radius in world units.
    float agentRadius{};
    /// Soft desired clearance; values below this may incur clearanceWeight cost.
    float preferredClearance{};
    /// Non-negative weight of the soft clearance penalty.
    float clearanceWeight{};
    /// Non-negative cost added to each accepted traversal step.
    float fixedTraversalCost{};

    /// Validates finite non-negative distances and costs.
    [[nodiscard]] bool valid() const noexcept;
};

/// Constraint-preserving shortcut, smoothing and corridor extraction options.
struct PostProcessPolicy {
    /// Enables visibility-based removal of unnecessary raw points.
    bool shortcutPath{true};
    /// Number of curve/subdivision passes; zero disables smoothing.
    std::uint32_t smoothingSubdivisions{};
    /// Relative cost increase tolerated when accepting a processed segment.
    float postProcessCostTolerance{0.05F};
    /// Corridor sample spacing in world units; zero selects the implementation default.
    float corridorSampleSpacing{};

    /// Validates finite non-negative processing parameters.
    [[nodiscard]] bool valid() const noexcept;
};

/// Speed envelope derived from path curvature.
struct TrajectoryPolicy {
    /// Maximum recommended linear speed.
    float maximumSpeed{1.0F};
    /// Maximum lateral acceleration used to reduce speed in curves.
    float maximumLateralAcceleration{1.0F};

    /// Validates positive finite motion limits.
    [[nodiscard]] bool valid() const noexcept;
};

/// Coarse-to-fine hierarchy guidance and fallback budget.
struct HierarchyPolicy {
    /// Enables coarse hierarchy guidance for sufficiently long requests.
    bool enabled{true};
    /// Minimum voxel-space separation before hierarchy guidance is attempted.
    std::size_t minimumDistanceVoxels{32};
    /// Hard expansion budget for the coarse search.
    std::size_t maximumExpandedNodes{50'000};

    /// Validates nonzero hierarchy thresholds when enabled.
    [[nodiscard]] bool valid() const noexcept;
};

/// Heading, turning, pitch and reverse constraints for kinematic A*.
struct KinematicLimits {
    /// Initial unit travel direction at the query start.
    Vec3 initialDirection{1.0F, 0.0F, 0.0F};
    /// Minimum geometric turn radius; zero disables this bound.
    float minimumTurningRadius{};
    /// Maximum heading change allowed for one expanded step.
    float maximumTurnRadiansPerStep{math::pi};
    /// Maximum absolute pitch from the host horizontal convention.
    float maximumPitchRadians{math::halfPi};
    /// Cost multiplier for vertical displacement relative to horizontal displacement.
    float verticalMovementCostMultiplier{1.0F};
    /// Enables reverse-motion states.
    bool allowReverse{};
    /// Additional non-negative cost multiplier applied to reverse travel.
    float reverseCostMultiplier{2.0F};
    /// Requires final facing to satisfy goalDirection/tolerance.
    bool requireGoalDirection{};
    /// Desired final unit direction when requireGoalDirection is enabled.
    Vec3 goalDirection{1.0F, 0.0F, 0.0F};
    /// Maximum angular difference from goalDirection in radians.
    float goalDirectionToleranceRadians{math::radians(10.0F)};

    /// Validates finite directions, angular ranges and cost multipliers.
    [[nodiscard]] bool valid() const noexcept;
};

/// Cooperative cancellation, deadline and optional per-query observation hooks.
struct QueryControl {
    /// Shared flag polled by the search; true requests cooperative cancellation.
    std::shared_ptr<const std::atomic_bool> cancellationFlag;
    /// Absolute monotonic deadline; max() disables deadline cancellation.
    std::chrono::steady_clock::time_point deadline{std::chrono::steady_clock::time_point::max()};
    /// Optional observer receiving bounded query diagnostics; may be called on worker threads.
    std::shared_ptr<NavigationQueryObserver> observer;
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
