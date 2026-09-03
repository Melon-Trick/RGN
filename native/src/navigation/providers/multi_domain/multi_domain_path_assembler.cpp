#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/path_composer.h>
#include <beyond_the_stars/navigation/providers/multi_domain/multi_domain_graph.h>
#include <beyond_the_stars/navigation/providers/multi_domain/multi_domain_path_assembler.h>
#include <beyond_the_stars/navigation/providers/multi_domain/multi_domain_route_search.h>
#include <beyond_the_stars/navigation/providers/multi_domain_planner.h>

#include <cstddef>
#include <utility>

namespace beyond_the_stars::multi_domain_detail {

MultiDomainPathResult MultiDomainPathAssembler::assemble(const MultiDomainGraph& graph,
                                                         DomainRouteSearchResult search) {
    MultiDomainPathResult result;
    result.highLevelExpansions = search.expansions;
    if (!search) {
        result.query = {search.status, {}, std::move(search.message)};
        return result;
    }

    Path combined;
    for (DomainRouteStep& step : search.route.steps) {
        const OrientedTransition& orientation = graph.orientations()[step.orientation];
        const auto sourceProvider = graph.provider(orientation.from);
        const detail::AppendedPathRange range =
            detail::PathComposer::appendSegment(combined, step.incomingPath);
        if (range) {
            result.segments.push_back(
                {orientation.from, sourceProvider->domain(), range.first, range.last});
        }
        static_cast<void>(
            detail::PathComposer::appendConnector(combined, {orientation.entry, 0, {}}));
        const std::size_t transitionPoint = detail::PathComposer::appendConnector(
            combined, {orientation.exit, 0, {}}, orientation.transition.traversalCost);
        result.transitions.push_back({orientation.transition.id,
                                      orientation.from,
                                      orientation.to,
                                      orientation.transition.action,
                                      transitionPoint,
                                      orientation.transition.traversalCost,
                                      orientation.transition.userData,
                                      orientation.transition.constraint});
    }

    const auto goalProvider = graph.provider(search.route.goalProvider);
    const detail::AppendedPathRange range =
        detail::PathComposer::appendSegment(combined, search.route.goalPath);
    if (range) {
        result.segments.push_back(
            {search.route.goalProvider, goalProvider->domain(), range.first, range.last});
    }
    result.query = {search.status, std::move(combined), std::move(search.message)};
    return result;
}

} // namespace beyond_the_stars::multi_domain_detail
