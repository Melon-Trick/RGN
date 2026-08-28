#include <BeyondTheStars/BeyondTheStars.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <memory>

namespace {
bool require(bool condition, const char* message) {
    if (!condition) std::cerr << message << '\n';
    return condition;
}

class RejectAllFilter final : public beyond_the_stars::NavigationQueryFilter {
public:
    bool allow(const beyond_the_stars::Volume&, beyond_the_stars::Int3,
               beyond_the_stars::Int3) const noexcept override { return false; }
};
}

int main() {
    using namespace beyond_the_stars;
    bool ok = true;
    const auto built = Volume::empty({{-4.0F,-4.0F,-4.0F},{4.0F,4.0F,4.0F}}, {1.0F,0.0F,1024});
    if (!built) return EXIT_FAILURE;
    built.volume->setOccupied({{-0.5F,-1.5F,-1.5F},{0.5F,1.5F,1.5F}}, true);
    Pathfinder finder;
    for (const auto algorithm : {SearchAlgorithm::aStar, SearchAlgorithm::thetaStar, SearchAlgorithm::lazyThetaStar}) {
        QueryOptions options;
        options.algorithm = algorithm;
        options.maximumExpandedNodes = 10'000;
        options.shortcutPath = true;
        options.smoothingSubdivisions = 4;
        options.trajectoryMaximumSpeed = 6.0F;
        options.trajectoryMaximumLateralAcceleration = 2.0F;
        const PathResult result = finder.find(*built.volume, {-3.5F,0.5F,0.5F}, {3.5F,0.5F,0.5F}, options);
        ok &= require(result.status == PathStatus::success, "every search algorithm must find the detour");
        ok &= require(result.path.points.size() >= 3, "blocked direct route must contain a detour");
        for (std::size_t index = 1; index < result.path.points.size(); ++index)
            ok &= require(Raycaster::lineOfSight(*built.volume, result.path.points[index-1].position,
                                                 result.path.points[index].position),
                          "every returned path segment must be collision-free");
        ok &= require(!result.path.corridor.empty() &&
                          result.path.volumeRevisions ==
                              std::vector<PathVolumeRevision>{{
                                  built.volume->id(), built.volume->revision()}} &&
                          result.path.postProcess.rawPointCount >= 3 &&
                          result.path.postProcess.finalPointCount ==
                              result.path.points.size(),
                      "every volume path must expose its validated volumetric corridor");
        bool slowedForCurvature{};
        for (const PathPoint& point : result.path.points) {
            ok &= require(point.direction.finite() &&
                              std::isfinite(point.clearance) &&
                              std::isfinite(point.curvature) &&
                              std::isfinite(point.recommendedSpeed) &&
                              point.recommendedSpeed > 0.0F &&
                              point.recommendedSpeed <= 6.0F,
                          "trajectory points must expose finite motion guidance");
            slowedForCurvature |= point.curvature > 0.0F &&
                                   point.recommendedSpeed < 6.0F;
        }
        ok &= require(slowedForCurvature,
                      "curved trajectory points must receive a lower safe speed");
    }
    QueryOptions limited;
    limited.maximumExpandedNodes = 1;
    const auto exhausted = finder.find(*built.volume, {-3.5F,0.5F,0.5F}, {3.5F,0.5F,0.5F}, limited);
    ok &= require(exhausted.status == PathStatus::budgetExceeded, "explicit search budget must be observable");
    QueryOptions invalidCost;
    invalidCost.fixedTraversalCost = std::numeric_limits<float>::infinity();
    ok &= require(finder.find(*built.volume, {-3.5F,0.5F,0.5F}, {3.5F,0.5F,0.5F}, invalidCost).status ==
                      PathStatus::invalidRequest,
                  "non-finite traversal costs must be rejected");
    QueryOptions invalidConnectivity;
    invalidConnectivity.connectivity = 7;
    ok &= require(finder.find(*built.volume, {-3.5F,0.5F,0.5F}, {3.5F,0.5F,0.5F}, invalidConnectivity).status ==
                      PathStatus::invalidRequest,
                  "unsupported connectivity must be rejected");
    QueryOptions invalidPostProcess;
    invalidPostProcess.postProcessCostTolerance =
        std::numeric_limits<float>::infinity();
    ok &= require(finder.find(*built.volume, {-3.5F,0.5F,0.5F},
                              {3.5F,0.5F,0.5F}, invalidPostProcess).status ==
                      PathStatus::invalidRequest,
                  "non-finite post-process settings must be rejected");
    QueryOptions filtered;
    filtered.queryFilter = std::make_shared<RejectAllFilter>();
    ok &= require(finder.find(*built.volume, {-3.5F,0.5F,0.5F},
                              {3.5F,0.5F,0.5F}, filtered).status == PathStatus::noPath,
                  "replaceable query filters must control neighbour expansion");
    QueryOptions customized;
    customized.heuristicCalculator = std::make_shared<NavigationEuclideanHeuristic>();
    customized.traversalCostCalculator = std::make_shared<NavigationEuclideanTraversalCost>();
    customized.maximumExpandedNodes = 10'000;
    ok &= require(NavigationAStar{}.find(*built.volume, {-3.5F,0.5F,0.5F},
                                    {3.5F,0.5F,0.5F}, customized).status ==
                      PathStatus::success,
                  "standalone A* must honor replaceable heuristic and traversal calculators");
    ok &= require(NavigationPathLibrary::findPath(
                      *built.volume, {-3.5F,0.5F,0.5F}, {3.5F,0.5F,0.5F}, customized).status ==
                      PathStatus::success,
                  "engine-free path library must expose the volume pathfinder");
    const auto longRange = Volume::empty(
        {{0.0F,0.0F,0.0F},{64.0F,64.0F,64.0F}}, {1.0F,0.0F,300'000});
    ok &= require(static_cast<bool>(longRange), "long-range hierarchy fixture must build");
    if (longRange) {
        QueryOptions hierarchical;
        hierarchical.algorithm = SearchAlgorithm::aStar;
        hierarchical.hierarchicalMinimumDistanceVoxels = 16;
        hierarchical.maximumExpandedNodes = 20'000;
        const auto guided = finder.find(*longRange.volume, {0.5F,0.5F,0.5F},
                                        {63.5F,63.5F,63.5F}, hierarchical);
        ok &= require(guided.status == PathStatus::success,
                      "hierarchically guided long path must reach its goal");
        ok &= require(guided.path.hierarchyLayer != NodeAddress::invalidLayer,
                      "long path must report the octree layer used for guidance");
        ok &= require(guided.path.hierarchyExpandedNodes > 0,
                      "long path must report coarse octree node expansions");
        ok &= require(!guided.path.hierarchyFallback,
                      "open-space hierarchy fixture must not require unconstrained fallback");
    }
    const auto fallbackVolume = Volume::empty(
        {{0.0F,0.0F,0.0F},{32.0F,32.0F,32.0F}}, {1.0F,0.0F,40'000});
    ok &= require(static_cast<bool>(fallbackVolume),
                  "hierarchy fallback fixture must build");
    if (fallbackVolume) {
        fallbackVolume.volume->setOccupied(
            {{15.9F,12.0F,0.0F},{17.1F,24.0F,32.0F}}, true);
        QueryOptions hierarchical;
        hierarchical.algorithm = SearchAlgorithm::aStar;
        hierarchical.hierarchicalMinimumDistanceVoxels = 8;
        hierarchical.maximumExpandedNodes = 100'000;
        const auto recovered = finder.find(
            *fallbackVolume.volume, {0.5F,16.5F,16.5F}, {31.5F,16.5F,16.5F}, hierarchical);
        ok &= require(recovered.status == PathStatus::success &&
                          recovered.path.hierarchyExpandedNodes > 0 &&
                          recovered.path.hierarchyFallback,
                      "a failed coarse corridor must fall back to complete voxel search");
    }
    QueryOptions invalidHierarchy;
    invalidHierarchy.maximumHierarchyExpandedNodes = 0;
    ok &= require(finder.find(*built.volume, {-3.5F,0.5F,0.5F},
                              {3.5F,0.5F,0.5F}, invalidHierarchy).status ==
                      PathStatus::invalidRequest,
                  "hierarchical pathfinding budgets must be explicit and non-zero");

    const auto firstCoordinated = Volume::empty(
        {{-4.0F,-2.0F,-2.0F},{1.0F,3.0F,3.0F}},
        {1.0F,0.0F,1'024});
    const auto secondCoordinated = Volume::empty(
        {{0.0F,-2.0F,-2.0F},{4.0F,3.0F,3.0F}},
        {1.0F,0.0F,1'024});
    ok &= require(firstCoordinated && secondCoordinated,
                  "coordinated path fixtures must build");
    if (firstCoordinated && secondCoordinated) {
        std::array<std::shared_ptr<Volume>, 2> volumes{
            firstCoordinated.volume, secondCoordinated.volume};
        QueryOptions coordinatedOptions;
        coordinatedOptions.algorithm = SearchAlgorithm::aStar;
        coordinatedOptions.connectivity = 6;
        coordinatedOptions.fixedTraversalCost = 2.0F;
        coordinatedOptions.shortcutPath = false;
        coordinatedOptions.useHierarchy = false;
        const PathResult coordinated = NavigationPathCoordinator{}.find(
            volumes, {-3.5F,0.5F,0.5F}, {3.5F,0.5F,0.5F},
            coordinatedOptions);
        ok &= require(coordinated.status == PathStatus::success,
                      "overlapping volumes must compose one path");
        ok &= require(coordinated.path.volumeRevision == 0 &&
                          coordinated.path.volumeRevisions.size() == 2 &&
                          std::find(
                              coordinated.path.volumeRevisions.begin(),
                              coordinated.path.volumeRevisions.end(),
                              PathVolumeRevision{firstCoordinated.volume->id(),
                                                 firstCoordinated.volume->revision()}) !=
                              coordinated.path.volumeRevisions.end() &&
                          std::find(
                              coordinated.path.volumeRevisions.begin(),
                              coordinated.path.volumeRevisions.end(),
                              PathVolumeRevision{secondCoordinated.volume->id(),
                                                 secondCoordinated.volume->revision()}) !=
                              coordinated.path.volumeRevisions.end(),
                      "a composed path must retain every volume generation");
        bool sawFirstCorridor{};
        bool sawSecondCorridor{};
        for (const NavigationPathCorridorSample& sample :
             coordinated.path.corridor) {
            sawFirstCorridor |= sample.volume == firstCoordinated.volume->id();
            sawSecondCorridor |= sample.volume == secondCoordinated.volume->id();
        }
        bool sawTypedBoundary{};
        for (std::size_t index = 1;
             index < coordinated.path.points.size(); ++index)
            sawTypedBoundary |=
                coordinated.path.points[index - 1].volume !=
                coordinated.path.points[index].volume;
        ok &= require(sawFirstCorridor && sawSecondCorridor,
                      "corridor samples must retain their owning volume");
        ok &= require(sawTypedBoundary,
                      "volume boundaries must remain explicitly typed");
        ok &= require(coordinated.path.length > 0.0F &&
                          coordinated.path.cost > coordinated.path.length,
                      "composition must preserve weighted traversal costs");
        ok &= require(coordinated.path.postProcess.rawPointCount > 0 &&
                          coordinated.path.postProcess.finalPointCount ==
                              coordinated.path.points.size(),
                      "composition must preserve post-process diagnostics");
    }

    const auto clearanceVolume = Volume::empty(
        {{0.0F,0.0F,0.0F},{12.0F,11.0F,5.0F}}, {1.0F,0.0F,100'000});
    ok &= require(static_cast<bool>(clearanceVolume),
                  "clearance fixture must build");
    if (clearanceVolume) {
        for (std::int32_t z = 0; z < 5; ++z)
            for (std::int32_t y = 0; y < 11; ++y)
                if (y != 6 && (y < 1 || y > 3)) {
                    const auto coordinate = clearanceVolume.volume->worldToVoxel(
                        {6.5F, static_cast<float>(y) + 0.5F,
                         static_cast<float>(z) + 0.5F});
                    if (coordinate)
                        clearanceVolume.volume->setOccupied(*coordinate, true);
                }

        QueryOptions shortestOptions;
        shortestOptions.algorithm = SearchAlgorithm::aStar;
        shortestOptions.connectivity = 6;
        shortestOptions.shortcutPath = false;
        shortestOptions.useHierarchy = false;
        const auto shortest = finder.find(
            *clearanceVolume.volume, {1.5F,6.5F,2.5F}, {10.5F,6.5F,2.5F},
            shortestOptions);
        ok &= require(shortest.status == PathStatus::success,
                      "shortest route must cross the narrow opening");

        QueryOptions saferOptions = shortestOptions;
        saferOptions.preferredClearance = 1.5F;
        saferOptions.clearanceWeight = 30.0F;
        saferOptions.shortcutPath = true;
        saferOptions.smoothingSubdivisions = 4;
        const auto safer = finder.find(
            *clearanceVolume.volume, {1.5F,6.5F,2.5F}, {10.5F,6.5F,2.5F},
            saferOptions);
        ok &= require(safer.status == PathStatus::success,
                      "clearance-aware route must remain complete");
        const auto crossesWideOpening = [](const PathResult& result) {
            for (const NavigationPathCorridorSample& sample : result.path.corridor)
                if (sample.center.x >= 6.0F && sample.center.x <= 7.0F &&
                    sample.center.y >= 1.0F && sample.center.y <= 4.0F)
                    return true;
            return false;
        };
        ok &= require(!crossesWideOpening(shortest) &&
                          crossesWideOpening(safer),
                      "clearance cost must prefer the wider corridor over the shorter gap");
        ok &= require(safer.path.minimumClearance >
                          shortest.path.minimumClearance,
                      "path diagnostics must report the safer route's larger clearance");
        ok &= require(safer.path.length > shortest.path.length &&
                          safer.path.cost >= safer.path.length,
                      "path length and weighted search cost must remain distinct");
        ok &= require(safer.path.postProcess.shortcutAttempts > 0 &&
                          !safer.path.postProcess.revertedToRawPath &&
                          NavigationPathPostProcessor::validate(
                              safer.path, *clearanceVolume.volume, saferOptions),
                      "clearance-aware routes must keep safe post-processing enabled");
        for (const NavigationPathCorridorSample& sample : safer.path.corridor)
            ok &= require(sample.availableRadius >= 0.0F,
                          "corridor samples must expose non-negative available radius");
    }

    const auto endpointVolume = Volume::empty(
        {{-4.0F,-4.0F,-4.0F},{4.0F,4.0F,4.0F}}, {0.5F,0.0F,16'384});
    ok &= require(static_cast<bool>(endpointVolume),
                  "exact-endpoint collision fixture must build");
    if (endpointVolume) {
        endpointVolume.volume->setOccupied(
            {{-0.5F,-3.0F,-1.0F},{0.5F,-0.5F,1.0F}}, true);
        QueryOptions exactEndpoints;
        exactEndpoints.algorithm = SearchAlgorithm::lazyThetaStar;
        exactEndpoints.maximumExpandedNodes = 50'000;
        const auto exact = finder.find(
            *endpointVolume.volume, {-3.5F,-2.0F,0.0F}, {1.0F,-2.0F,0.0F},
            exactEndpoints);
        ok &= require(exact.status == PathStatus::success,
                      "Lazy Theta* must detour around an endpoint-adjacent obstacle");
        for (std::size_t index = 1; index < exact.path.points.size(); ++index)
            ok &= require(Raycaster::lineOfSight(
                              *endpointVolume.volume,
                              exact.path.points[index - 1].position,
                              exact.path.points[index].position),
                          "exact requested endpoints must not invalidate a voxel-center path");
    }
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
