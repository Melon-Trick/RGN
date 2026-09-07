#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/path_composer.h>
#include <beyond_the_stars/planning/multi_domain/multi_domain_graph.h>
#include <beyond_the_stars/planning/multi_domain/multi_domain_path_assembler.h>
#include <beyond_the_stars/planning/multi_domain/multi_domain_planner.h>
#include <beyond_the_stars/planning/multi_domain/multi_domain_route_search.h>

#include <algorithm>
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
        const auto& sourceProvider = graph.provider(orientation.from);
        const detail::AppendedPathRange range =
            detail::PathComposer::appendSegment(combined, step.incomingPath);
        if (range) {
            result.segments.push_back(
                {orientation.from, sourceProvider->domain(), range.first, range.last});
        }
        static_cast<void>(detail::PathComposer::appendConnector(combined, {step.entry, 0, {}}));
        const std::size_t transitionPoint = detail::PathComposer::appendConnector(
            combined, {step.exit, 0, {}}, orientation.transition->traversalCost);
        result.transitions.push_back({orientation.transition->id,
                                      orientation.from,
                                      orientation.to,
                                      orientation.transition->action,
                                      transitionPoint,
                                      orientation.transition->traversalCost,
                                      orientation.transition->userData,
                                      orientation.transition->constraint});
        result.transitions.back().transitionRevision = orientation.revision;
        if (orientation.reversed) {
            // Materialize only the selected traversal. Graph directions borrow one authored rail;
            // reversing an exported copy preserves all readers and the original registration.
            auto& constraint = result.transitions.back().constraint;
            std::swap(constraint.entryDirection, constraint.exitDirection);
            constraint.entryDirection = constraint.entryDirection * -1.0F;
            constraint.exitDirection = constraint.exitDirection * -1.0F;
            std::ranges::reverse(constraint.guidePoints);
        }
    }

    const auto& goalProvider = graph.provider(search.route.goalProvider);
    const detail::AppendedPathRange range =
        detail::PathComposer::appendSegment(combined, search.route.goalPath);
    if (range) {
        result.segments.push_back(
            {search.route.goalProvider, goalProvider->domain(), range.first, range.last});
    }
    result.query = {search.status, std::move(combined), std::move(search.message)};
    for (auto& segment : result.segments)
        search.readSet.stamp(segment);
    return result;
}

} // namespace beyond_the_stars::multi_domain_detail
