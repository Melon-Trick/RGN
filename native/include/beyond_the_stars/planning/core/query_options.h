#pragma once

#include <beyond_the_stars/navigation/configuration/navigation_defaults.h>
#include <beyond_the_stars/navigation/foundation/math_constants.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <atomic>
#include <chrono>
#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

namespace beyond_the_stars {

class Volume;
class NavigationPathHeuristicCalculator;
class NavigationPathTraversalCostCalculator;
class NavigationQueryFilter;
class NavigationQueryPolicy;
class NavigationQueryObserver;
class RetainedMemoryBudget;

/// Global/fine search strategy selected for one query.
enum class SearchAlgorithm {
    /// Conventional graph A* over configured connectivity.
    aStar,
    /// Any-angle Theta* with eager line-of-sight validation.
    thetaStar,
    /// Any-angle Lazy Theta* with deferred line-of-sight validation.
    lazyThetaStar,
    /// Direction-state A* honoring KinematicLimits.
    kinematicAStar,
    /// Uniform-cost graph search; no heuristic or hierarchy restriction.
    dijkstra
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
    bool operator==(const SearchPolicy&) const noexcept = default;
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
    /// Extra cost per vertical world unit (Z-up); zero preserves the existing metric.
    float slopeWeight{};
    /// Additional cost per explicit traversal action, including off-mesh Ground links.
    float actionWeight{};

    /// Validates finite non-negative distances and costs.
    [[nodiscard]] bool valid() const noexcept;
    bool operator==(const TraversalPolicy&) const noexcept = default;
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
    /// Positive values request owned selected-cell geometry and bound cells per provider query.
    /// Zero preserves legacy behavior (Ground/Surface retain topology; Volume omits it).
    std::size_t maximumCorridorCells{
        configuration::defaults::pathfinding::postProcess::maximumCorridorCells};

    PostProcessPolicy& corridor(std::size_t maximumCells) noexcept {
        maximumCorridorCells = maximumCells;
        return *this;
    }

    /// Validates finite non-negative processing parameters.
    [[nodiscard]] bool valid() const noexcept;
    bool operator==(const PostProcessPolicy&) const noexcept = default;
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
    bool operator==(const TrajectoryPolicy&) const noexcept = default;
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
    bool operator==(const HierarchyPolicy&) const noexcept = default;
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
    bool operator==(const KinematicLimits&) const noexcept = default;
};

/// Value-semantic part of a query that can change the produced path.
///
/// Execution controls and plugin objects are deliberately excluded. Caches can therefore compare
/// one complete contract instead of mirroring every individual QueryOptions field.
struct QueryPathPolicy {
    SearchPolicy search;
    TraversalPolicy traversal;
    PostProcessPolicy postProcessing;
    TrajectoryPolicy trajectory;
    HierarchyPolicy hierarchy;
    KinematicLimits kinematic;

    bool operator==(const QueryPathPolicy&) const noexcept = default;
};

/// Cooperative cancellation, deadline and optional per-query observation hooks.
struct QueryControl {
    /// Caller-owned flag polled by the search; true requests cooperative cancellation.
    std::shared_ptr<const std::atomic_bool> cancellationFlag;
    /// Runtime-owned flags composed by every nested scheduler/service layer.
    std::vector<std::shared_ptr<const std::atomic_bool>> runtimeCancellationFlags;
    /// Absolute monotonic deadline; max() disables deadline cancellation.
    std::chrono::steady_clock::time_point deadline{std::chrono::steady_clock::time_point::max()};
    /// Optional observer receiving bounded query diagnostics; may be called on worker threads.
    std::shared_ptr<NavigationQueryObserver> observer;
    /// Optional shared admission ledger for query scratch. Search entry points with Engine/planner
    /// ownership override an incoming ledger and propagate it to nested providers. Moving-formation
    /// execution preserves an explicit ledger and uses its retained owner only when absent.
    /// This is execution context, not a
    /// cache-key policy or a private quota per provider. Null preserves standalone operation.
    /// Participating backends must admit storage before allocation and release it on every exit.
    /// Covers multi-domain/Surface scratch, SVO endpoint/portal projection, fine/coarse search,
    /// reconstruction and coordinated route indices; not clearance caches, post-processing,
    /// every backend or returned payload. Standalone World queries need an explicit resource.
    std::shared_ptr<RetainedMemoryBudget> memoryBudget;

    /// Adds one owning-runtime signal without replacing signals installed by an outer layer.
    void addRuntimeCancellationFlag(std::shared_ptr<const std::atomic_bool> flag) {
        if (!flag)
            return;
        for (const auto& existing : runtimeCancellationFlags)
            if (existing == flag)
                return;
        runtimeCancellationFlags.push_back(std::move(flag));
    }

    [[nodiscard]] bool cancellationRequested() const noexcept {
        if (cancellationFlag && cancellationFlag->load(std::memory_order_relaxed))
            return true;
        for (const auto& flag : runtimeCancellationFlags)
            if (flag && flag->load(std::memory_order_relaxed))
                return true;
        return false;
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
    /// Domain-neutral host policy, retained through queued execution. Legacy voxel policies
    /// remain composable; the generic policy runs after their base decision/cost.
    std::shared_ptr<const NavigationQueryPolicy> generic;
    /// Identity comparison for retained caches; policy implementations must remain immutable.
    bool operator==(const QueryPolicySet&) const noexcept = default;
};

/// Complete value-semantic configuration for one navigation query.
///
/// @par Strategy and invariants
/// Algorithm, traversal, post-process, trajectory, hierarchy and kinematic choices form one
/// immutable path policy. pathPolicy() is the canonical cache identity: adding any option that can
/// alter a route also requires adding it to QueryPathPolicy, equality tests and ABI configuration.
/// Cancellation, deadlines and observers affect execution only and are deliberately excluded.
///
/// @par Quality contract
/// Ordinary A* uses heuristicWeight == 1 for graph optimality under an admissible heuristic.
/// Weighted search is an explicit quality/performance trade-off. Post-processing may shorten a
/// route only while preserving traversal constraints, semantic actions and the valid corridor.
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

    /// Retains optional expansion telemetry independently of path policy/cache identity.
    QueryOptions& observe(std::shared_ptr<NavigationQueryObserver> value) noexcept {
        execution.observer = std::move(value);
        return *this;
    }

    QueryOptions& customPolicy(std::shared_ptr<const NavigationQueryPolicy> value) noexcept {
        policies.generic = std::move(value);
        return *this;
    }

    /// Validates every numeric policy. Shared pointers may be null.
    [[nodiscard]] bool valid() const noexcept;

    /// Returns the complete value-semantic path contract used by deterministic caches.
    [[nodiscard]] QueryPathPolicy pathPolicy() const noexcept {
        return {search, traversal, postProcessing, trajectory, hierarchy, kinematic};
    }
};

} // namespace beyond_the_stars
