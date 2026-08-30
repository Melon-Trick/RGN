#include <beyond_the_stars/navigation/navigation.h>

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <vector>

namespace {

bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

} // namespace

int main() {
    using namespace beyond_the_stars;
    bool ok = true;

    const std::vector<NavigationConnectivityNode> abstractNodes{
        {1, {{0.0F, 0.0F, 0.0F}, {2.0F, 2.0F, 2.0F}}},
        {2, {{3.0F, 0.0F, 0.0F}, {5.0F, 2.0F, 2.0F}}},
        {3, {{6.0F, 0.0F, 0.0F}, {8.0F, 2.0F, 2.0F}}}};
    const std::vector<NavigationPortal> abstractPortals{
        {1, 2, {2.0F, 1.0F, 1.0F}, {3.0F, 1.0F, 1.0F}, 1.0F, 12},
        {2, 3, {5.0F, 1.0F, 1.0F}, {6.0F, 1.0F, 1.0F}, 1.0F, 23},
        {1, 3, {2.0F, 1.0F, 1.0F}, {6.0F, 1.0F, 1.0F}, 100.0F, 13}};
    NavigationConnectivityGraph topology;
    ok &= require(topology.rebuild(abstractNodes, abstractPortals),
                  "an explicit directed portal topology must build");
    const NavigationRoute cheapest = topology.route(1, 3);
    ok &= require(cheapest && cheapest.nodes == std::vector<NavigationTopologyNodeId>({1, 2, 3})
                      && cheapest.portals.size() == 2 && cheapest.portals.front().userData == 12
                      && cheapest.portals.back().userData == 23,
                  "topology routing must select the cheapest directed portals");
    ok &=
        require(!topology.route(3, 1), "missing reverse portals must keep a topology directional");

    const std::uint64_t generation = topology.generation();
    const std::vector<NavigationPortal> invalidPortals{
        {1, 2, {20.0F, 1.0F, 1.0F}, {3.0F, 1.0F, 1.0F}, 0.0F, 0}};
    ok &= require(!topology.rebuild(abstractNodes, invalidPortals)
                      && topology.generation() == generation
                      && topology.route(1, 3).nodes == cheapest.nodes,
                  "an invalid portal rebuild must leave the published topology intact");

    const auto first = Volume::empty({{0.0F, 0.0F, 0.0F}, {4.0F, 4.0F, 4.0F}}, {1.0F, 0.0F, 4'096});
    const auto second =
        Volume::empty({{4.0F, 0.0F, 0.0F}, {8.0F, 4.0F, 4.0F}}, {1.0F, 0.0F, 4'096});
    if (!first || !second)
        return EXIT_FAILURE;
    const std::vector<std::shared_ptr<Volume>> volumes{first.volume, second.volume};
    const std::vector<NavigationConnectivityNode> volumeNodes{
        {first.volume->id(), first.volume->volumeBounds()},
        {second.volume->id(), second.volume->volumeBounds()}};
    constexpr float portalCost = 7.25F;
    constexpr std::uint64_t portalData = 0xB375U;
    const std::vector<NavigationPortal> volumePortals{{first.volume->id(),
                                                       second.volume->id(),
                                                       {3.5F, 1.5F, 1.5F},
                                                       {4.5F, 1.5F, 1.5F},
                                                       portalCost,
                                                       portalData}};
    NavigationConnectivityGraph volumeTopology;
    if (!volumeTopology.rebuild(volumeNodes, volumePortals))
        return EXIT_FAILURE;
    const NavigationRoute route = volumeTopology.route(first.volume->id(), second.volume->id());
    QueryOptions options;
    options.search.algorithm = SearchAlgorithm::aStar;
    options.search.connectivity = 6;
    options.postProcessing.shortcutPath = false;
    options.hierarchy.enabled = false;
    const PathResult coordinated = NavigationPlanner::findPathAlongRoute(
        volumes, {0.5F, 1.5F, 1.5F}, {7.5F, 1.5F, 1.5F}, route, options);
    ok &= require(coordinated && coordinated.path.portalTraversals.size() == 1,
                  "coordinated paths must retain their typed portal traversal");
    if (coordinated && coordinated.path.portalTraversals.size() == 1) {
        const PathPortalTraversal& traversal = coordinated.path.portalTraversals.front();
        ok &= require(
            traversal.portal.from == first.volume->id()
                && traversal.portal.to == second.volume->id()
                && traversal.portal.userData == portalData
                && traversal.portal.traversalCost == portalCost
                && traversal.pathPointIndex < coordinated.path.points.size()
                && coordinated.path.points[traversal.pathPointIndex].volume == second.volume->id()
                && std::abs(coordinated.path.cost - coordinated.path.length - portalCost) < 1.0e-4F,
            "portal identity, entry point and additional cost must survive composition");
    }

    NavigationRoute malformed = route;
    malformed.portals.front().entry = {40.0F, 1.5F, 1.5F};
    ok &= require(NavigationPlanner::findPathAlongRoute(
                      volumes, {0.5F, 1.5F, 1.5F}, {7.5F, 1.5F, 1.5F}, malformed, options)
                          .status
                      == PathStatus::invalidRequest,
                  "the coordinator must reject portals outside their declared volumes");

    VolumeRegistry explicitWorld;
    ok &= require(explicitWorld.publishWorld(volumes, volumePortals),
                  "a registry must publish volumes and explicit portals atomically");
    const std::uint64_t worldGeneration = explicitWorld.generation();
    const auto explicitSnapshot = explicitWorld.captureSnapshot();
    const PathResult publishedForward =
        explicitSnapshot->findPath({0.5F, 1.5F, 1.5F}, {7.5F, 1.5F, 1.5F}, options);
    ok &= require(
        publishedForward && publishedForward.path.portalTraversals.size() == 1
            && publishedForward.path.portalTraversals.front().portal.userData == portalData
            && explicitSnapshot->findPath({7.5F, 1.5F, 1.5F}, {0.5F, 1.5F, 1.5F}, options).status
                   == PathStatus::noPath,
        "snapshots must preserve directed explicit world topology");
    ok &= require(!explicitWorld.publishWorld(volumes, malformed.portals)
                      && explicitWorld.generation() == worldGeneration
                      && static_cast<bool>(
                          explicitWorld.findPath({0.5F, 1.5F, 1.5F}, {7.5F, 1.5F, 1.5F}, options)),
                  "an invalid world publication must preserve the previous generation");

    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
