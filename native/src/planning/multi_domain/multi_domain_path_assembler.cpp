#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/path_composer.h>
#include <rgn/planning/multi_domain/multi_domain_graph.h>
#include <rgn/planning/multi_domain/multi_domain_path_assembler.h>
#include <rgn/planning/multi_domain/multi_domain_planner.h>
#include <rgn/planning/multi_domain/multi_domain_route_search.h>

#include <algorithm>
#include <cstddef>
#include <utility>

namespace rgn::multi_domain_detail {

MultiDomainPathResult MultiDomainPathAssembler::assemble(const MultiDomainGraph& graph,
                                                         DomainRouteSearchResult search) {
    MultiDomainPathResult result;
    result.highLevelExpansions = search.expansions;
    if (!search) {
        result.query = {search.status, {}, std::move(search.message)};
        return result;
    }

    Path combined;
    for (std::size_t index = 0; index < search.route.steps.size(); ++index) {
        const DomainRouteStep& step = search.route.steps[index];
        const OrientedTransition& orientation = graph.orientations()[step.orientation];
        PathPoint entry{step.entry}, exit{step.exit};
        if (orientation.transition->portal) {
            const Path& following = index + 1 < search.route.steps.size()
                                        ? search.route.steps[index + 1].incomingPath
                                        : search.route.goalPath;
            if (step.incomingPath.empty() || following.empty())
                return {
                    {PathStatus::noPath, {}, "continuous portal has no provider-local endpoints"},
                    {},
                    {},
                    search.expansions};
            // A continuous aperture's representatives are search targets, not authored action
            // endpoints. Retain the exact provider-resolved points and their metadata; inserting
            // the theoretical crossing again can create an unowned point after projection.
            // This selects two existing values in O(1) time/state, with no provider callback or
            // allocation. It does not merge nearby points or certify the chord between surfaces.
            entry = step.incomingPath.points.back();
            exit = following.points.front();
        }
        const auto& sourceProvider = graph.provider(orientation.from);
        const detail::AppendedPathRange range =
            detail::PathComposer::appendSegment(combined, step.incomingPath);
        if (range) {
            result.segments.push_back(
                {orientation.from, sourceProvider->domain(), range.first, range.last});
        }
        static_cast<void>(detail::PathComposer::appendConnector(combined, entry));
        const std::size_t transitionPoint = detail::PathComposer::appendConnector(
            combined, exit, orientation.transition->traversalCost);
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

} // namespace rgn::multi_domain_detail
