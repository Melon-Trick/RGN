#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_domain_route.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_path.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/trajectory/motion_route_layout.h>

#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

namespace beyond_the_stars::motion_detail {

std::optional<std::vector<ExecutionSpan>> providerExecutionSpans(const Path& path,
                                                                 DomainSegment original) {
    if (path.empty() || !validPathDiscontinuities(path) || original.provider == 0
        || original.firstPathPoint > original.lastPathPoint
        || original.lastPathPoint - original.firstPathPoint != path.points.size() - 1)
        return std::nullopt;
    if (path.discontinuities.empty())
        return std::vector<ExecutionSpan>{{original, {}, {}}};
    if (original.domain != navigation_domains::ground || path.topology.size() != 1
        || !path.portalTraversals.empty())
        return std::nullopt;
    const auto& topology = path.topology.front();
    const auto& view = topology.geometry;
    if (topology.firstPathPoint != 0 || topology.lastPathPoint != path.points.size() - 1
        || !view.valid() || view.snapshot->domain != original.domain)
        return std::nullopt;
    const auto cells = view.cells();
    std::vector<ExecutionSpan> spans;
    spans.reserve(path.discontinuities.size() + 1);
    std::size_t firstCell{};
    std::size_t firstPoint{};
    std::size_t occurrence{};
    for (std::size_t cellIndex = 0; cellIndex < cells.size(); ++cellIndex) {
        const auto& cell = cells[cellIndex];
        if (!cell.transition)
            continue;
        if (occurrence >= path.discontinuities.size() || cellIndex == firstCell)
            return std::nullopt;
        const auto& link = path.discontinuities[occurrence++];
        if (link.source != view.snapshot->source || link.reference != cell.reference
            || link.entryPathPoint < firstPoint)
            return std::nullopt;
        const auto takeoff = path.points[link.entryPathPoint].position;
        const auto landing = path.points[link.exitPathPoint].position;
        const auto a = view.snapshot->vertices[cell.firstVertex];
        const auto b = view.snapshot->vertices[cell.firstVertex + 1];
        if (!((takeoff == a && landing == b) || (takeoff == b && landing == a)))
            return std::nullopt;
        TransitionTraversal action;
        action.action = navigation_actions::groundLink;
        action.fromProvider = original.provider;
        action.toProvider = original.provider;
        action.pathPointIndex = original.firstPathPoint + link.entryPathPoint;
        // Ground already charged geometric link length in the source route. There is no
        // additional registered-transition penalty to charge again on this departure.
        action.providerLink =
            NavigationProviderLink{original.domain, link.source, link.reference, takeoff, landing};
        spans.push_back({{original.provider,
                          original.domain,
                          original.firstPathPoint + firstPoint,
                          original.firstPathPoint + link.entryPathPoint},
                         NavigationCorridorView{
                             view.snapshot, view.firstCell + firstCell, cellIndex - firstCell},
                         std::move(action)});
        firstCell = cellIndex + 1;
        firstPoint = link.exitPathPoint;
    }
    if (occurrence != path.discontinuities.size() || firstCell >= cells.size())
        return std::nullopt;
    spans.push_back({{original.provider,
                      original.domain,
                      original.firstPathPoint + firstPoint,
                      original.lastPathPoint},
                     NavigationCorridorView{
                         view.snapshot, view.firstCell + firstCell, cells.size() - firstCell},
                     {}});
    return spans;
}

} // namespace beyond_the_stars::motion_detail
