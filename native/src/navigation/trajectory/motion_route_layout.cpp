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
    if (path.discontinuities.empty()
        && (path.topology.size() <= 1 || original.domain != navigation_domains::ground))
        return std::vector<ExecutionSpan>{{original, {}, {}}};
    if (original.domain != navigation_domains::ground || path.topology.empty()
        || !path.portalTraversals.empty())
        return std::nullopt;

    // One streamed provider may return several immutable build snapshots. Their explicit path
    // intervals must cover the route and share exactly one waypoint at each seamless boundary.
    // Never merge their reference namespaces or infer a connection from geometric proximity.
    std::size_t previousEnd{};
    for (const auto& topology : path.topology) {
        if (topology.firstPathPoint != previousEnd
            || topology.firstPathPoint >= topology.lastPathPoint
            || topology.lastPathPoint >= path.points.size() || !topology.geometry.valid()
            || topology.geometry.snapshot->domain != original.domain)
            return std::nullopt;
        previousEnd = topology.lastPathPoint;
    }
    if (previousEnd != path.points.size() - 1)
        return std::nullopt;

    std::vector<ExecutionSpan> spans;
    spans.reserve(path.discontinuities.size() + path.topology.size());
    std::size_t occurrence{};
    for (std::size_t topologyIndex = 0; topologyIndex < path.topology.size(); ++topologyIndex) {
        const auto& topology = path.topology[topologyIndex];
        const auto& view = topology.geometry;
        const auto cells = view.cells();
        std::size_t firstCell{};
        std::size_t firstPoint = topology.firstPathPoint;
        for (std::size_t cellIndex = 0; cellIndex < cells.size(); ++cellIndex) {
            const auto& cell = cells[cellIndex];
            if (!cell.transition)
                continue;
            if (occurrence >= path.discontinuities.size() || cellIndex == firstCell)
                return std::nullopt;
            const auto& link = path.discontinuities[occurrence++];
            if (link.source != view.snapshot->source || link.reference != cell.reference
                || link.entryPathPoint < firstPoint || link.exitPathPoint > topology.lastPathPoint)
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
            // Ground already charged geometric link length in the source route.
            action.providerLink = NavigationProviderLink{
                original.domain, link.source, link.reference, takeoff, landing};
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
        if (firstCell >= cells.size())
            return std::nullopt;
        std::optional<TransitionTraversal> boundary;
        if (topologyIndex + 1 < path.topology.size()) {
            boundary.emplace();
            boundary->fromProvider = original.provider;
            boundary->toProvider = original.provider;
            boundary->pathPointIndex = original.firstPathPoint + topology.lastPathPoint;
        }
        spans.push_back({{original.provider,
                          original.domain,
                          original.firstPathPoint + firstPoint,
                          original.firstPathPoint + topology.lastPathPoint},
                         NavigationCorridorView{
                             view.snapshot, view.firstCell + firstCell, cells.size() - firstCell},
                         std::move(boundary)});
    }
    if (occurrence != path.discontinuities.size())
        return std::nullopt;
    return spans;
}

} // namespace beyond_the_stars::motion_detail
