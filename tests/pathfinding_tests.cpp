#include <nav3d/nav3d.hpp>

#include <cstdlib>
#include <iostream>

namespace {
bool require(bool condition, const char* message) {
    if (!condition) std::cerr << message << '\n';
    return condition;
}
}

int main() {
    using namespace nav3d;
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
        ok &= require(result.status == PathStatus::success, "every Nav3D search algorithm must find the detour");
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
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
