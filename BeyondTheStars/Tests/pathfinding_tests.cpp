#include <beyond_the_stars/beyond_the_stars.hpp>

#include <cstdlib>
#include <iostream>
#include <limits>
#include <memory>

namespace {
bool require(bool condition, const char* message) {
    if (!condition) std::cerr << message << '\n';
    return condition;
}

class RejectAllFilter final : public beyond_the_stars::Nav3DQueryFilter {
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
        const PathResult result = finder.find(*built.volume, {-3.5F,0.5F,0.5F}, {3.5F,0.5F,0.5F}, options);
        ok &= require(result.status == PathStatus::success, "every search algorithm must find the detour");
        ok &= require(result.path.points.size() >= 3, "blocked direct route must contain a detour");
        for (std::size_t index = 1; index < result.path.points.size(); ++index)
            ok &= require(Raycaster::lineOfSight(*built.volume, result.path.points[index-1].position,
                                                 result.path.points[index].position),
                          "every returned path segment must be collision-free");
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
    QueryOptions filtered;
    filtered.queryFilter = std::make_shared<RejectAllFilter>();
    ok &= require(finder.find(*built.volume, {-3.5F,0.5F,0.5F},
                              {3.5F,0.5F,0.5F}, filtered).status == PathStatus::noPath,
                  "replaceable query filters must control neighbour expansion");
    QueryOptions customized;
    customized.heuristicCalculator = std::make_shared<Nav3DEuclideanHeuristic>();
    customized.traversalCostCalculator = std::make_shared<Nav3DEuclideanTraversalCost>();
    customized.maximumExpandedNodes = 10'000;
    ok &= require(Nav3DAStar{}.find(*built.volume, {-3.5F,0.5F,0.5F},
                                    {3.5F,0.5F,0.5F}, customized).status ==
                      PathStatus::success,
                  "standalone A* must honor replaceable heuristic and traversal calculators");
    ok &= require(Nav3DPathLibrary::findPath(
                      *built.volume, {-3.5F,0.5F,0.5F}, {3.5F,0.5F,0.5F}, customized).status ==
                      PathStatus::success,
                  "engine-free path library must expose the volume pathfinder");
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
