#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/navigation.h>
#include <beyond_the_stars/planning/core/navigation_query_observer.h>
#include <beyond_the_stars/planning/search/kinematic_search_context.h>
#include <beyond_the_stars/planning/search/search_context.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <memory>
#include <queue>
#include <vector>

namespace {
bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

class RejectAllFilter final : public beyond_the_stars::NavigationQueryFilter {
public:
    bool allow(const beyond_the_stars::Volume&,
               beyond_the_stars::Int3,
               beyond_the_stars::Int3) const noexcept override {
        return false;
    }
};

class TripleCostFilter final : public beyond_the_stars::NavigationQueryFilter {
public:
    bool allow(const beyond_the_stars::Volume&,
               beyond_the_stars::Int3,
               beyond_the_stars::Int3) const noexcept override {
        return true;
    }
    float costMultiplier(const beyond_the_stars::Volume&,
                         beyond_the_stars::Int3,
                         beyond_the_stars::Int3) const noexcept override {
        return 3.0F;
    }
};

class CancelVolumeSearch final : public beyond_the_stars::NavigationQueryObserver {
public:
    void expanded(beyond_the_stars::VolumeId, beyond_the_stars::Int3, float) noexcept override {
        observedCharge = budget->used();
        cancel->store(true);
    }
    std::shared_ptr<beyond_the_stars::RetainedMemoryBudget> budget;
    std::shared_ptr<std::atomic_bool> cancel;
    std::size_t observedCharge{};
};

template <class Pending, class Order>
bool frontierPriorityContract() {
    // Expected extraction order: smallest estimate, then deepest path for equal estimates.
    const std::array<float, 6> estimates{0.0F,
                                         std::numeric_limits<float>::denorm_min(),
                                         1.0F,
                                         1.0F,
                                         std::nextafter(1.0F, 2.0F),
                                         std::numeric_limits<float>::max()};
    const std::array<float, 6> costs{0.0F, 0.0F, 0.75F, 0.25F, 1.0F, 2.0F};
    std::array<std::size_t, 6> insertion{0, 1, 2, 3, 4, 5};
    std::size_t permutations{};
    do {
        std::priority_queue<Pending, std::vector<Pending>, Order> frontier;
        for (const auto index : insertion) {
            Pending node{};
            node.estimatedTotalCost = estimates[index];
            node.pathCost = costs[index];
            frontier.push(node);
        }
        for (std::size_t index = 0; index < estimates.size(); ++index) {
            const auto node = frontier.top();
            frontier.pop();
            if (!require(node.estimatedTotalCost == estimates[index]
                             && node.pathCost == costs[index],
                         "frontier extraction must preserve priority for every insertion order"))
                return false;
        }
        ++permutations;
    } while (std::next_permutation(insertion.begin(), insertion.end()));

    Pending lhs{};
    Pending rhs{};
    lhs.estimatedTotalCost = -0.0F;
    rhs.estimatedTotalCost = 0.0F;
    lhs.pathCost = 0.0F;
    rhs.pathCost = -0.0F;
    const Order order;
    bool ok = require(permutations == 720 && !order(lhs, rhs) && !order(rhs, lhs),
                      "equal costs and signed zeros must remain equivalent priorities");
    lhs.estimatedTotalCost = rhs.estimatedTotalCost = std::numeric_limits<float>::infinity();
    lhs.pathCost = 1.0F;
    rhs.pathCost = 2.0F;
    ok &= require(order(lhs, rhs) && !order(rhs, lhs),
                  "equal infinite estimates must retain the path-cost tie break");
    return ok;
}

bool volumeScratchAdmission() {
    using namespace beyond_the_stars;
    const auto built = Volume::empty({{0, 0, 0}, {32, 8, 8}}, {1.0F, 0.0F, 65'536});
    if (!require(static_cast<bool>(built), "volume scratch fixture must build"))
        return false;
    constexpr Vec3 start{1.5F, 3.5F, 3.5F};
    constexpr Vec3 goal{30.5F, 3.5F, 3.5F};
    bool ok = true;
    for (const auto algorithm : {SearchAlgorithm::aStar,
                                 SearchAlgorithm::thetaStar,
                                 SearchAlgorithm::lazyThetaStar,
                                 SearchAlgorithm::kinematicAStar}) {
        for (const bool hierarchy : {false, true}) {
            QueryOptions options;
            options.search.algorithm = algorithm;
            options.hierarchy.enabled = hierarchy;
            options.hierarchy.minimumDistanceVoxels = 2;
            options.kinematic.initialDirection = {1, 0, 0};
            const auto reference = NavigationPlanner::findPath(*built.volume, start, goal, options);
            if (!require(reference.status == PathStatus::success,
                         "volume scratch fixture must be reachable"))
                return false;
            ok &= require(!hierarchy || reference.path.hierarchyExpandedNodes > 0,
                          "hierarchical admission fixture must actually execute coarse search");
            auto budget = std::make_shared<RetainedMemoryBudget>(1'048'576);
            options.execution.memoryBudget = budget;
            for (const std::size_t available :
                 {0U, 128U, 1024U, 4096U, 32768U, 131072U, 1048576U}) {
                auto pressure = budget->tryReserve(budget->maximum() - available);
                if (!pressure)
                    return false;
                const auto result =
                    NavigationPlanner::findPath(*built.volume, start, goal, options);
                ok &= require(budget->used() == budget->maximum() - available,
                              "all volume search scratch must be released on every exit");
                if (result.status == PathStatus::success) {
                    ok &= require(available != 0,
                                  "an exhausted shared ledger must refuse volume search");
                    ok &= require(result.path.points.size() == reference.path.points.size()
                                      && result.path.expandedNodes == reference.path.expandedNodes
                                      && result.path.length == reference.path.length,
                                  "admission must not change volume search results");
                    if (result.path.points.size() == reference.path.points.size())
                        for (std::size_t index = 0; index < result.path.points.size(); ++index)
                            ok &=
                                require(result.path.points[index].position
                                            == reference.path.points[index].position,
                                        "admitted volume path points must match unbudgeted search");
                } else {
                    ok &=
                        require(result.status == PathStatus::budgetExceeded && result.path.empty(),
                                "memory refusal must return an empty budgetExceeded result");
                }
                if (available == budget->maximum())
                    ok &= require(result.status == PathStatus::success,
                                  "release of memory pressure must allow retry without rebuilding");
            }
            auto cancel = std::make_shared<CancelVolumeSearch>();
            cancel->budget = budget;
            cancel->cancel = std::make_shared<std::atomic_bool>(false);
            options.execution.observer = cancel;
            options.execution.cancellationFlag = cancel->cancel;
            const auto cancelled = NavigationPlanner::findPath(*built.volume, start, goal, options);
            ok &= require(cancelled.status == PathStatus::cancelled && cancel->observedCharge > 0
                              && budget->used() == 0,
                          "cancellation after expansion must release admitted SVO scratch");
            auto pressure = budget->tryReserve(budget->maximum());
            ok &= require(
                pressure
                    && NavigationPlanner::findPath(*built.volume, start, goal, options).status
                           == PathStatus::cancelled,
                "pre-cancellation must take precedence over memory refusal");
            options.execution.cancellationFlag.reset();
            options.execution.observer.reset();
            options.execution.deadline = std::chrono::steady_clock::time_point::min();
            ok &= require(NavigationPlanner::findPath(*built.volume, start, goal, options).status
                              == PathStatus::timedOut,
                          "an expired query must not start allocating search scratch");
        }
    }
    return ok;
}

bool blockedProjectionAdmission() {
    using namespace beyond_the_stars;
    const auto built = Volume::empty({{0, 0, 0}, {16, 16, 16}}, {1, 0, 4096});
    if (!require(static_cast<bool>(built), "blocked projection fixture must build"))
        return false;
    built.volume->setOccupied({{4.01F, 4.01F, 4.01F}, {11.99F, 11.99F, 11.99F}}, true);
    QueryOptions options;
    options.execution.memoryBudget = std::make_shared<RetainedMemoryBudget>(0);
    const auto result =
        NavigationPlanner::findPath(*built.volume, {7.5F, 7.5F, 7.5F}, {7.5F, 7.5F, 7.5F}, options);
    bool ok =
        require(result.status == PathStatus::budgetExceeded && result.path.empty()
                    && result.message == "volume projection scratch memory budget exceeded",
                "blocked endpoint projection must not bypass a full budget via a trivial path");
    options.execution.memoryBudget.reset();
    const auto reference =
        NavigationPlanner::findPath(*built.volume, {7.5F, 7.5F, 7.5F}, {7.5F, 7.5F, 7.5F}, options);
    if (!require(reference.status == PathStatus::success, "projection reference must be reachable"))
        return false;
    auto budget = std::make_shared<RetainedMemoryBudget>(1'048'576);
    options.execution.memoryBudget = budget;
    for (const std::size_t available : {0U, 128U, 1024U, 4096U, 16384U, 1048576U}) {
        auto pressure = budget->tryReserve(budget->maximum() - available);
        if (!pressure)
            return false;
        const auto retried = NavigationPlanner::findPath(
            *built.volume, {7.5F, 7.5F, 7.5F}, {7.5F, 7.5F, 7.5F}, options);
        ok &= require(budget->used() == budget->maximum() - available,
                      "projection scratch must release all capacities on success or refusal");
        if (retried.status == PathStatus::success) {
            ok &= require(retried.path.points.size() == reference.path.points.size()
                              && retried.path.points.front().position
                                     == reference.path.points.front().position
                              && retried.path.points.back().position
                                     == reference.path.points.back().position,
                          "admitted projection must preserve endpoint selection");
        } else {
            ok &= require(retried.status == PathStatus::budgetExceeded && retried.path.empty(),
                          "projection quota failure must not masquerade as unreachable geometry");
        }
        if (available == budget->maximum())
            ok &= require(retried.status == PathStatus::success,
                          "projection must recover after memory pressure is released");
    }
    return ok;
}
} // namespace

namespace {
bool offCenterEndpoints() {
    using namespace beyond_the_stars;
    auto built = Volume::empty({{-16, -16, -2}, {16, 16, 14}}, {.5F});
    if (!require(static_cast<bool>(built), "off-center endpoint fixture builds"))
        return false;
    auto& volume = *built.volume;
    volume.setOccupied({{-1.49F, -1.99F, -.49F}, {1.49F, 1.99F, 6.49F}}, true);
    const Vec3 target{2, 0, 3};
    const auto cell = volume.worldToVoxel(target);
    if (!require(cell.has_value(), "endpoint belongs to the fixture"))
        return false;
    const auto center = volume.voxelCenter(*cell);
    QueryOptions options;
    options.traversal.agentRadius = .4F;
    bool ok = require(VolumeTrajectoryConstraint(volume).permitsSegment(center, target, .4F),
                      "continuous body clears the off-center destination");
    for (bool reverse : {false, true}) {
        const auto a = reverse ? target : center, b = reverse ? center : target;
        ok &= require(NavigationPathPostProcessor::evaluateSegment(volume, a, b, options).valid,
                      "segment validation must accept a continuously certified endpoint");
        auto oversized = options;
        oversized.traversal.agentRadius = .6F;
        ok &= require(!NavigationPathPostProcessor::evaluateSegment(volume, a, b, oversized).valid,
                      "endpoint refinement must still reject actual body overlap");
        for (const auto algorithm : {SearchAlgorithm::aStar,
                                     SearchAlgorithm::thetaStar,
                                     SearchAlgorithm::lazyThetaStar,
                                     SearchAlgorithm::dijkstra}) {
            options.search.algorithm = algorithm;
            const Vec3 start = reverse ? target : Vec3{-7, -6, 3};
            const Vec3 goal = reverse ? Vec3{-7, -6, 3} : target;
            const auto path = NavigationPlanner::findPath(volume, start, goal, options);
            ok &= require(path && path.path.points.front().position == start
                              && path.path.points.back().position == goal,
                          "both exact endpoints survive a turn around the obstacle");
            if (path) {
                ok &= require(NavigationPathPostProcessor::validate(path.path, volume, options),
                              "the exact-endpoint route passes the public validator");
                for (std::size_t i = 1; i < path.path.points.size(); ++i)
                    ok &= require(
                        VolumeTrajectoryConstraint(volume).permitsSegment(
                            path.path.points[i - 1].position, path.path.points[i].position, .4F),
                        "every restored chord is continuously body-safe");
            }
        }
    }
    volume.setOccupied(*cell, true);
    ok &= require(
        !NavigationPathPostProcessor::evaluateSegment(volume, center, target, options).valid,
        "an edited occupied destination invalidates the connector");
    return ok;
}

} // namespace

int main() {
    using namespace beyond_the_stars;
    bool ok = volumeScratchAdmission();
    ok &= offCenterEndpoints();
    ok &= frontierPriorityContract<pathfinding_detail::PendingSearchNode,
                                   pathfinding_detail::PendingSearchNodeOrder>();
    ok &= frontierPriorityContract<pathfinding_detail::PendingKinematicState,
                                   pathfinding_detail::PendingKinematicStateOrder>();
    ok &= blockedProjectionAdmission();
    const auto built =
        Volume::empty({{-4.0F, -4.0F, -4.0F}, {4.0F, 4.0F, 4.0F}}, {1.0F, 0.0F, 1024});
    if (!built)
        return EXIT_FAILURE;
    built.volume->setOccupied({{-0.5F, -1.5F, -1.5F}, {0.5F, 1.5F, 1.5F}}, true);
    for (const auto algorithm :
         {SearchAlgorithm::aStar, SearchAlgorithm::thetaStar, SearchAlgorithm::lazyThetaStar}) {
        QueryOptions options;
        options.search.algorithm = algorithm;
        options.search.maximumExpandedNodes = 10'000;
        options.postProcessing.shortcutPath = true;
        options.postProcessing.smoothingSubdivisions = 4;
        options.trajectory.maximumSpeed = 6.0F;
        options.trajectory.maximumLateralAcceleration = 2.0F;
        const PathResult result = NavigationPlanner::findPath(
            *built.volume, {-3.5F, 0.5F, 0.5F}, {3.5F, 0.5F, 0.5F}, options);
        ok &= require(result.status == PathStatus::success,
                      "every search algorithm must find the detour");
        ok &= require(result.path.points.size() >= 3, "blocked direct route must contain a detour");
        for (std::size_t index = 1; index < result.path.points.size(); ++index)
            ok &= require(Raycaster::lineOfSight(*built.volume,
                                                 result.path.points[index - 1].position,
                                                 result.path.points[index].position),
                          "every returned path segment must be collision-free");
        ok &= require(!result.path.corridor.empty()
                          && result.path.volumeRevisions
                                 == std::vector<PathVolumeRevision>{{built.volume->id(),
                                                                     built.volume->revision()}}
                          && result.path.postProcess.rawPointCount >= 3
                          && result.path.postProcess.finalPointCount == result.path.points.size(),
                      "every volume path must expose its validated volumetric corridor");
        bool slowedForCurvature{};
        for (const PathPoint& point : result.path.points) {
            ok &= require(point.direction.finite() && std::isfinite(point.clearance)
                              && std::isfinite(point.curvature)
                              && std::isfinite(point.recommendedSpeed)
                              && point.recommendedSpeed > 0.0F && point.recommendedSpeed <= 6.0F,
                          "trajectory points must expose finite motion guidance");
            slowedForCurvature |= point.curvature > 0.0F && point.recommendedSpeed < 6.0F;
        }
        ok &=
            require(slowedForCurvature, "curved trajectory points must receive a lower safe speed");
    }
    QueryOptions limited;
    limited.search.maximumExpandedNodes = 1;
    const auto exhausted = NavigationPlanner::findPath(
        *built.volume, {-3.5F, 0.5F, 0.5F}, {3.5F, 0.5F, 0.5F}, limited);
    ok &= require(exhausted.status == PathStatus::budgetExceeded,
                  "explicit search budget must be observable");
    QueryOptions invalidCost;
    invalidCost.traversal.fixedTraversalCost = std::numeric_limits<float>::infinity();
    ok &= require(NavigationPlanner::findPath(
                      *built.volume, {-3.5F, 0.5F, 0.5F}, {3.5F, 0.5F, 0.5F}, invalidCost)
                          .status
                      == PathStatus::invalidRequest,
                  "non-finite traversal costs must be rejected");
    QueryOptions invalidConnectivity;
    invalidConnectivity.search.connectivity = 7;
    ok &= require(NavigationPlanner::findPath(
                      *built.volume, {-3.5F, 0.5F, 0.5F}, {3.5F, 0.5F, 0.5F}, invalidConnectivity)
                          .status
                      == PathStatus::invalidRequest,
                  "unsupported connectivity must be rejected");
    QueryOptions invalidPostProcess;
    invalidPostProcess.postProcessing.postProcessCostTolerance =
        std::numeric_limits<float>::infinity();
    ok &= require(NavigationPlanner::findPath(
                      *built.volume, {-3.5F, 0.5F, 0.5F}, {3.5F, 0.5F, 0.5F}, invalidPostProcess)
                          .status
                      == PathStatus::invalidRequest,
                  "non-finite post-process settings must be rejected");
    QueryOptions invalidTrajectory;
    invalidTrajectory.trajectory.maximumSpeed = 0.0F;
    ok &= require(NavigationPlanner::findPath(
                      *built.volume, {-3.5F, 0.5F, 0.5F}, {3.5F, 0.5F, 0.5F}, invalidTrajectory)
                          .status
                      == PathStatus::invalidRequest,
                  "non-positive trajectory limits must be rejected");
    QueryOptions invalidKinematics;
    invalidKinematics.kinematic.maximumPitchRadians = std::numeric_limits<float>::infinity();
    ok &= require(NavigationPlanner::findPath(
                      *built.volume, {-3.5F, 0.5F, 0.5F}, {3.5F, 0.5F, 0.5F}, invalidKinematics)
                          .status
                      == PathStatus::invalidRequest,
                  "non-finite kinematic settings must be rejected");
    QueryOptions multipliedCost;
    multipliedCost.policies.queryFilter = std::make_shared<TripleCostFilter>();
    const auto multipliedSegment = NavigationPathPostProcessor::evaluateSegment(
        *built.volume, {-3.5F, 0.5F, 0.5F}, {-2.5F, 0.5F, 0.5F}, multipliedCost);
    ok &= require(multipliedSegment.valid && std::abs(multipliedSegment.cost - 3.0F) < 1.0e-4F,
                  "post-processing must apply query-filter cost multipliers");
    QueryOptions filtered;
    filtered.policies.queryFilter = std::make_shared<RejectAllFilter>();
    ok &= require(NavigationPlanner::findPath(
                      *built.volume, {-3.5F, 0.5F, 0.5F}, {3.5F, 0.5F, 0.5F}, filtered)
                          .status
                      == PathStatus::noPath,
                  "replaceable query filters must control neighbour expansion");
    QueryOptions customized;
    customized.policies.heuristicCalculator = std::make_shared<NavigationEuclideanHeuristic>();
    customized.policies.traversalCostCalculator =
        std::make_shared<NavigationEuclideanTraversalCost>();
    customized.search.maximumExpandedNodes = 10'000;
    customized.search.algorithm = SearchAlgorithm::aStar;
    ok &= require(NavigationPlanner::findPath(
                      *built.volume, {-3.5F, 0.5F, 0.5F}, {3.5F, 0.5F, 0.5F}, customized)
                          .status
                      == PathStatus::success,
                  "standalone A* must honor replaceable heuristic and traversal calculators");
    ok &= require(NavigationPlanner::findPath(
                      *built.volume, {-3.5F, 0.5F, 0.5F}, {3.5F, 0.5F, 0.5F}, customized)
                          .status
                      == PathStatus::success,
                  "engine-free path library must expose the volume pathfinder");
    const auto longRange =
        Volume::empty({{0.0F, 0.0F, 0.0F}, {64.0F, 64.0F, 64.0F}}, {1.0F, 0.0F, 300'000});
    ok &= require(static_cast<bool>(longRange), "long-range hierarchy fixture must build");
    if (longRange) {
        QueryOptions hierarchical;
        hierarchical.search.algorithm = SearchAlgorithm::aStar;
        hierarchical.hierarchy.minimumDistanceVoxels = 16;
        hierarchical.search.maximumExpandedNodes = 20'000;
        const auto guided = NavigationPlanner::findPath(
            *longRange.volume, {0.5F, 0.5F, 0.5F}, {63.5F, 63.5F, 63.5F}, hierarchical);
        ok &= require(guided.status == PathStatus::success,
                      "hierarchically guided long path must reach its goal");
        ok &= require(guided.path.hierarchyLayer != NodeAddress::invalidLayer,
                      "long path must report the octree layer used for guidance");
        ok &= require(guided.path.hierarchyExpandedNodes > 0,
                      "long path must report coarse octree node expansions");
        ok &= require(!guided.path.hierarchyFallback,
                      "open-space hierarchy fixture must not require unconstrained fallback");
    }
    const auto fallbackVolume =
        Volume::empty({{0.0F, 0.0F, 0.0F}, {32.0F, 32.0F, 32.0F}}, {1.0F, 0.0F, 40'000});
    ok &= require(static_cast<bool>(fallbackVolume), "hierarchy fallback fixture must build");
    if (fallbackVolume) {
        fallbackVolume.volume->setOccupied({{15.9F, 12.0F, 0.0F}, {17.1F, 24.0F, 32.0F}}, true);
        QueryOptions hierarchical;
        hierarchical.search.algorithm = SearchAlgorithm::aStar;
        hierarchical.hierarchy.minimumDistanceVoxels = 8;
        hierarchical.search.maximumExpandedNodes = 100'000;
        const auto recovered = NavigationPlanner::findPath(
            *fallbackVolume.volume, {0.5F, 16.5F, 16.5F}, {31.5F, 16.5F, 16.5F}, hierarchical);
        ok &= require(recovered.status == PathStatus::success
                          && recovered.path.hierarchyExpandedNodes > 0
                          && recovered.path.hierarchyFallback,
                      "a failed coarse corridor must fall back to complete voxel search");
    }
    QueryOptions invalidHierarchy;
    invalidHierarchy.hierarchy.maximumExpandedNodes = 0;
    ok &= require(NavigationPlanner::findPath(
                      *built.volume, {-3.5F, 0.5F, 0.5F}, {3.5F, 0.5F, 0.5F}, invalidHierarchy)
                          .status
                      == PathStatus::invalidRequest,
                  "hierarchical pathfinding budgets must be explicit and non-zero");

    const auto firstCoordinated =
        Volume::empty({{-4.0F, -2.0F, -2.0F}, {1.0F, 3.0F, 3.0F}}, {1.0F, 0.0F, 1'024});
    const auto secondCoordinated =
        Volume::empty({{0.0F, -2.0F, -2.0F}, {4.0F, 3.0F, 3.0F}}, {1.0F, 0.0F, 1'024});
    ok &= require(firstCoordinated && secondCoordinated, "coordinated path fixtures must build");
    if (firstCoordinated && secondCoordinated) {
        std::array<std::shared_ptr<Volume>, 2> volumes{firstCoordinated.volume,
                                                       secondCoordinated.volume};
        QueryOptions coordinatedOptions;
        coordinatedOptions.search.algorithm = SearchAlgorithm::aStar;
        coordinatedOptions.search.connectivity = 6;
        coordinatedOptions.traversal.fixedTraversalCost = 2.0F;
        coordinatedOptions.postProcessing.shortcutPath = false;
        coordinatedOptions.hierarchy.enabled = false;
        const PathResult coordinated = NavigationPlanner::findPath(
            volumes, {-3.5F, 0.5F, 0.5F}, {3.5F, 0.5F, 0.5F}, coordinatedOptions);
        ok &= require(coordinated.status == PathStatus::success,
                      "overlapping volumes must compose one path");
        ok &= require(coordinated.path.volumeRevision == 0
                          && coordinated.path.volumeRevisions.size() == 2
                          && std::find(coordinated.path.volumeRevisions.begin(),
                                       coordinated.path.volumeRevisions.end(),
                                       PathVolumeRevision{firstCoordinated.volume->id(),
                                                          firstCoordinated.volume->revision()})
                                 != coordinated.path.volumeRevisions.end()
                          && std::find(coordinated.path.volumeRevisions.begin(),
                                       coordinated.path.volumeRevisions.end(),
                                       PathVolumeRevision{secondCoordinated.volume->id(),
                                                          secondCoordinated.volume->revision()})
                                 != coordinated.path.volumeRevisions.end(),
                      "a composed path must retain every volume generation");
        bool sawFirstCorridor{};
        bool sawSecondCorridor{};
        for (const NavigationPathCorridorSample& sample : coordinated.path.corridor) {
            sawFirstCorridor |= sample.volume == firstCoordinated.volume->id();
            sawSecondCorridor |= sample.volume == secondCoordinated.volume->id();
        }
        bool sawTypedBoundary{};
        for (std::size_t index = 1; index < coordinated.path.points.size(); ++index)
            sawTypedBoundary |=
                coordinated.path.points[index - 1].volume != coordinated.path.points[index].volume;
        ok &= require(sawFirstCorridor && sawSecondCorridor,
                      "corridor samples must retain their owning volume");
        ok &= require(sawTypedBoundary, "volume boundaries must remain explicitly typed");
        ok &= require(coordinated.path.portalTraversals.size() == 1
                          && coordinated.path.portalTraversals.front().portal.from
                                 == firstCoordinated.volume->id()
                          && coordinated.path.portalTraversals.front().portal.to
                                 == secondCoordinated.volume->id()
                          && coordinated.path.portalTraversals.front().pathPointIndex
                                 < coordinated.path.points.size(),
                      "automatic world topology must retain its oriented portal");
        ok &= require(coordinated.path.length > 0.0F
                          && coordinated.path.cost > coordinated.path.length,
                      "composition must preserve weighted traversal costs");
        ok &= require(coordinated.path.postProcess.rawPointCount > 0
                          && coordinated.path.postProcess.finalPointCount
                                 == coordinated.path.points.size(),
                      "composition must preserve post-process diagnostics");
        coordinatedOptions.execution.memoryBudget = std::make_shared<RetainedMemoryBudget>(0);
        const auto denied = NavigationPlanner::findPath(
            volumes, {-3.5F, 0.5F, 0.5F}, {3.5F, 0.5F, 0.5F}, coordinatedOptions);
        ok &= require(denied.status == PathStatus::budgetExceeded && denied.path.empty()
                          && denied.message == "coordinated volume scratch memory budget exceeded"
                          && coordinatedOptions.execution.memoryBudget->used() == 0,
                      "coordinated route indices must obey shared admission without leaking");
        coordinatedOptions.execution.memoryBudget =
            std::make_shared<RetainedMemoryBudget>(1'048'576);
        const auto admitted = NavigationPlanner::findPath(
            volumes, {-3.5F, 0.5F, 0.5F}, {3.5F, 0.5F, 0.5F}, coordinatedOptions);
        ok &= require(admitted.status == PathStatus::success
                          && admitted.path.length == coordinated.path.length
                          && admitted.path.points.size() == coordinated.path.points.size()
                          && admitted.path.portalTraversals.size() == 1
                          && coordinatedOptions.execution.memoryBudget->used() == 0,
                      "coordinated admission must preserve the composed route and release scratch");
    }

    const auto clearanceVolume =
        Volume::empty({{0.0F, 0.0F, 0.0F}, {12.0F, 11.0F, 5.0F}}, {1.0F, 0.0F, 100'000});
    ok &= require(static_cast<bool>(clearanceVolume), "clearance fixture must build");
    if (clearanceVolume) {
        for (std::int32_t z = 0; z < 5; ++z)
            for (std::int32_t y = 0; y < 11; ++y)
                if (y != 6 && (y < 1 || y > 3)) {
                    const auto coordinate = clearanceVolume.volume->worldToVoxel(
                        {6.5F, static_cast<float>(y) + 0.5F, static_cast<float>(z) + 0.5F});
                    if (coordinate)
                        clearanceVolume.volume->setOccupied(*coordinate, true);
                }

        QueryOptions shortestOptions;
        shortestOptions.search.algorithm = SearchAlgorithm::aStar;
        shortestOptions.search.connectivity = 6;
        shortestOptions.postProcessing.shortcutPath = false;
        shortestOptions.hierarchy.enabled = false;
        const auto shortest = NavigationPlanner::findPath(
            *clearanceVolume.volume, {1.5F, 6.5F, 2.5F}, {10.5F, 6.5F, 2.5F}, shortestOptions);
        ok &= require(shortest.status == PathStatus::success,
                      "shortest route must cross the narrow opening");

        QueryOptions saferOptions = shortestOptions;
        saferOptions.traversal.preferredClearance = 1.5F;
        saferOptions.traversal.clearanceWeight = 30.0F;
        saferOptions.postProcessing.shortcutPath = true;
        saferOptions.postProcessing.smoothingSubdivisions = 4;
        const auto safer = NavigationPlanner::findPath(
            *clearanceVolume.volume, {1.5F, 6.5F, 2.5F}, {10.5F, 6.5F, 2.5F}, saferOptions);
        ok &= require(safer.status == PathStatus::success,
                      "clearance-aware route must remain complete");
        const auto crossesWideOpening = [](const PathResult& result) {
            for (const NavigationPathCorridorSample& sample : result.path.corridor)
                if (sample.center.x >= 6.0F && sample.center.x <= 7.0F && sample.center.y >= 1.0F
                    && sample.center.y <= 4.0F)
                    return true;
            return false;
        };
        ok &= require(!crossesWideOpening(shortest) && crossesWideOpening(safer),
                      "clearance cost must prefer the wider corridor over the shorter gap");
        ok &= require(safer.path.minimumClearance > shortest.path.minimumClearance,
                      "path diagnostics must report the safer route's larger clearance");
        ok &= require(safer.path.length > shortest.path.length
                          && safer.path.cost >= safer.path.length,
                      "path length and weighted search cost must remain distinct");
        ok &= require(safer.path.postProcess.shortcutAttempts > 0
                          && !safer.path.postProcess.revertedToRawPath
                          && NavigationPathPostProcessor::validate(
                              safer.path, *clearanceVolume.volume, saferOptions),
                      "clearance-aware routes must keep safe post-processing enabled");
        for (const NavigationPathCorridorSample& sample : safer.path.corridor)
            ok &= require(sample.availableRadius >= 0.0F,
                          "corridor samples must expose non-negative available radius");
    }

    const auto endpointVolume =
        Volume::empty({{-4.0F, -4.0F, -4.0F}, {4.0F, 4.0F, 4.0F}}, {0.5F, 0.0F, 16'384});
    ok &= require(static_cast<bool>(endpointVolume), "exact-endpoint collision fixture must build");
    if (endpointVolume) {
        endpointVolume.volume->setOccupied({{-0.5F, -3.0F, -1.0F}, {0.5F, -0.5F, 1.0F}}, true);
        QueryOptions exactEndpoints;
        exactEndpoints.search.algorithm = SearchAlgorithm::lazyThetaStar;
        exactEndpoints.search.maximumExpandedNodes = 50'000;
        const auto exact = NavigationPlanner::findPath(
            *endpointVolume.volume, {-3.5F, -2.0F, 0.0F}, {1.0F, -2.0F, 0.0F}, exactEndpoints);
        ok &= require(exact.status == PathStatus::success,
                      "Lazy Theta* must detour around an endpoint-adjacent obstacle");
        for (std::size_t index = 1; index < exact.path.points.size(); ++index)
            ok &= require(Raycaster::lineOfSight(*endpointVolume.volume,
                                                 exact.path.points[index - 1].position,
                                                 exact.path.points[index].position),
                          "exact requested endpoints must not invalidate a voxel-center path");
    }
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
