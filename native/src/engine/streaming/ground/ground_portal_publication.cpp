#include <beyond_the_stars/engine/streaming/ground/ground_navigation_stream.h>
#include <beyond_the_stars/engine/streaming/ground/ground_navigation_stream_state.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/navigation/ground/topology/ground_portal_generator.h>
#include <beyond_the_stars/planning/core/navigation_domain_route.h>
#include <beyond_the_stars/planning/multi_domain/multi_domain_planner.h>

#include <stdexcept>
#include <utility>
#include <vector>

namespace beyond_the_stars {

std::vector<NavTransitionId>
GroundNavigationStream::Implementation::rebuildPortals(const TileMap& candidates,
                                                       const GroundBuildSettings& settings) {
    std::vector<ground::portal_detail::PortalTile> views;
    views.reserve(candidates.size());
    for (const auto& [coordinate, record] : candidates)
        views.push_back({coordinate, record.coreBounds, record.providerId, record.provider});
    // The generator sorts lattice coordinates itself; pre-sorting these views duplicates work.
    const auto connections = ground::portal_detail::generatePortals(views, settings);
    std::vector<NavTransitionId> created;
    created.reserve(connections.size());
    for (const NavTransitionId transition : portalTransitions)
        static_cast<void>(planner.removeTransition(transition));
    for (const auto& connection : connections) {
        NavDomainTransition transition;
        transition.fromProvider = connection.fromProvider;
        transition.toProvider = connection.toProvider;
        transition.entry = connection.entry;
        transition.exit = connection.exit;
        // Geometry contributes distance once in the planner; a seam adds no action cost.
        transition.portal = connection.portal;
        transition.bidirectional = true;
        const auto identifier = planner.addTransition(std::move(transition));
        if (!identifier)
            throw std::runtime_error("Ground portal registration failed");
        created.push_back(*identifier);
    }
    return created;
}

} // namespace beyond_the_stars
