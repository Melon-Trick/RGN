#include <beyond_the_stars/navigation/foundation/memory/budget_allocator.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/multi_domain/multi_domain_graph.h>
#include <beyond_the_stars/planning/multi_domain/multi_domain_portal_refinement.h>
#include <beyond_the_stars/planning/multi_domain/multi_domain_route_search.h>
#include <beyond_the_stars/world/topology/navigation_transition_portal.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <optional>
#include <span>
#include <utility>

namespace beyond_the_stars::multi_domain_detail {
namespace {

// Numerical endpoint equality only: never a radius for joining disconnected surfaces.
constexpr float endpointEpsilonSquared = 1.0e-6F;

struct Corner {
    Vec3 position;
    std::size_t portal{};
};

double area(Vec3 a, Vec3 b, Vec3 c) noexcept {
    return (static_cast<double>(b.x) - static_cast<double>(a.x))
               * (static_cast<double>(c.y) - static_cast<double>(a.y))
           - (static_cast<double>(b.y) - static_cast<double>(a.y))
                 * (static_cast<double>(c.x) - static_cast<double>(a.x));
}

bool sameXY(Vec3 a, Vec3 b) noexcept {
    return a.x == b.x && a.y == b.y;
}

bool interrupted(const QueryOptions& options, DomainRouteSearchResult& search) {
    if (options.execution.cancellationRequested()) {
        search.status = PathStatus::cancelled;
    } else if (std::chrono::steady_clock::now() >= options.execution.deadline) {
        search.status = PathStatus::timedOut;
    } else {
        return false;
    }
    search.message = "continuous portal refinement interrupted";
    return true;
}

foundation_detail::BudgetVector<Corner> funnel(std::span<const NavigationTransitionPortal> portals,
                                               Vec3 start,
                                               Vec3 goal,
                                               const QueryOptions& options,
                                               DomainRouteSearchResult& search) {
    foundation_detail::BudgetVector<Corner> corners{search.route.steps.get_allocator().resource()};
    corners.push_back({start, 0});
    Corner apex{start, 0};
    Corner left = apex;
    Corner right = apex;
    for (std::size_t index = 1; index <= portals.size() + 1; ++index) {
        if (interrupted(options, search))
            return {};
        const Vec3 nextLeft = index <= portals.size() ? portals[index - 1].entry[0] : goal;
        const Vec3 nextRight = index <= portals.size() ? portals[index - 1].entry[1] : goal;
        if (area(apex.position, right.position, nextRight) >= 0.0) {
            if (sameXY(apex.position, right.position)
                || area(apex.position, left.position, nextRight) < 0.0) {
                right = {nextRight, index};
            } else {
                corners.push_back(left);
                apex = left;
                left = apex;
                right = apex;
                index = apex.portal;
                continue;
            }
        }
        if (area(apex.position, left.position, nextLeft) <= 0.0) {
            if (sameXY(apex.position, left.position)
                || area(apex.position, right.position, nextLeft) > 0.0) {
                left = {nextLeft, index};
            } else {
                corners.push_back(right);
                apex = right;
                left = apex;
                right = apex;
                index = apex.portal;
            }
        }
    }
    corners.push_back({goal, portals.size() + 1});
    return corners;
}

std::optional<float>
crossingParameter(Vec3 start, Vec3 end, const NavigationTransitionPortal& portal) {
    const Vec3 a = portal.entry[0];
    const Vec3 b = portal.entry[1];
    const double dx = static_cast<double>(end.x) - static_cast<double>(start.x);
    const double dy = static_cast<double>(end.y) - static_cast<double>(start.y);
    const double px = static_cast<double>(b.x) - static_cast<double>(a.x);
    const double py = static_cast<double>(b.y) - static_cast<double>(a.y);
    const double denominator = dx * py - dy * px;
    double parameter{};
    if (denominator == 0.0) {
        // A path along a seam may share an interval with it. Select its forward endpoint.
        parameter = ((static_cast<double>(end.x) - static_cast<double>(a.x)) * px
                     + (static_cast<double>(end.y) - static_cast<double>(a.y)) * py)
                    / (px * px + py * py);
    } else {
        parameter = ((static_cast<double>(a.x) - static_cast<double>(start.x)) * dy
                     - (static_cast<double>(a.y) - static_cast<double>(start.y)) * dx)
                    / denominator;
    }
    const float clamped = static_cast<float>(std::clamp(parameter, 0.0, 1.0));
    const Vec3 point = a + (b - a) * clamped;
    const double lengthSquared = dx * dx + dy * dy;
    const double along =
        lengthSquared == 0.0
            ? 0.0
            : std::clamp(((static_cast<double>(point.x) - static_cast<double>(start.x)) * dx
                          + (static_cast<double>(point.y) - static_cast<double>(start.y)) * dy)
                             / lengthSquared,
                         0.0,
                         1.0);
    const double errorX =
        static_cast<double>(point.x) - (static_cast<double>(start.x) + along * dx);
    const double errorY =
        static_cast<double>(point.y) - (static_cast<double>(start.y) + along * dy);
    if (errorX * errorX + errorY * errorY > static_cast<double>(endpointEpsilonSquared))
        return std::nullopt;
    return clamped;
}

bool reaches(const PathResult& path, Vec3 start, Vec3 goal) {
    return path.status == PathStatus::success && !path.path.points.empty()
           && std::isfinite(path.path.cost) && path.path.cost >= 0.0F
           && std::isfinite(path.path.length) && path.path.length >= 0.0F
           && distanceSquared(path.path.points.front().position, start) <= endpointEpsilonSquared
           && distanceSquared(path.path.points.back().position, goal) <= endpointEpsilonSquared;
}

void refineRun(const MultiDomainGraph& graph,
               const QueryOptions& options,
               DomainRouteSearchResult& search,
               std::size_t begin,
               std::size_t end) {
    auto& steps = search.route.steps;
    Path& suffix = end < steps.size() ? steps[end].incomingPath : search.route.goalPath;
    if (steps[begin].incomingPath.empty() || suffix.empty())
        return;
    const Vec3 start = steps[begin].incomingPath.points.front().position;
    const Vec3 goal = suffix.points.back().position;
    const auto memory = steps.get_allocator().resource();
    foundation_detail::BudgetVector<NavigationTransitionPortal> portals{memory};
    portals.reserve(end - begin);
    for (std::size_t index = begin; index < end; ++index) {
        const auto& orientation = graph.orientations()[steps[index].orientation];
        const auto& portal = *orientation.transition->portal;
        portals.push_back(orientation.reversed ? portal.reversed() : portal);
    }
    const auto corners = funnel(portals, start, goal, options, search);
    if (corners.empty())
        return;
    foundation_detail::BudgetVector<std::pair<Vec3, Vec3>> crossings{memory};
    crossings.reserve(portals.size());
    std::size_t corner = 1;
    for (std::size_t index = 0; index < portals.size(); ++index) {
        while (corner + 1 < corners.size() && corners[corner].portal < index + 1)
            ++corner;
        const auto parameter = crossingParameter(
            corners[corner - 1].position, corners[corner].position, portals[index]);
        if (!parameter)
            return;
        const auto& portal = portals[index];
        crossings.emplace_back(portal.entry[0] + (portal.entry[1] - portal.entry[0]) * *parameter,
                               portal.exit[0] + (portal.exit[1] - portal.exit[0]) * *parameter);
    }
    // Keep the original paths until the entire proposed run has passed validation and scoring.
    foundation_detail::BudgetVector<Path> replacement{memory};
    replacement.reserve(portals.size() + 1);
    double oldCost = static_cast<double>(suffix.cost);
    double oldLength = static_cast<double>(suffix.length);
    double newCost{};
    double newLength{};
    Vec3 current = start;
    for (std::size_t index = begin; index <= end; ++index) {
        if (interrupted(options, search))
            return;
        const bool last = index == end;
        const auto& orientation = graph.orientations()[steps[last ? end - 1 : index].orientation];
        const auto& provider = graph.provider(last ? orientation.to : orientation.from);
        const Vec3 target = last ? goal : crossings[index - begin].first;
        PathResult path = search.readSet.find(
            last ? orientation.to : orientation.from, provider, current, target, options);
        if (path.status == PathStatus::cancelled || path.status == PathStatus::timedOut) {
            search.status = path.status;
            search.message = std::move(path.message);
            return;
        }
        if (!reaches(path, current, target))
            return;
        newCost += static_cast<double>(path.path.cost);
        newLength += static_cast<double>(path.path.length);
        replacement.push_back(std::move(path.path));
        if (!last) {
            const auto& step = steps[index];
            const double oldCrossing = static_cast<double>(distance(step.entry, step.exit));
            oldCost += static_cast<double>(step.incomingPath.cost) + oldCrossing;
            oldLength += static_cast<double>(step.incomingPath.length) + oldCrossing;
            current = crossings[index - begin].second;
            const double newCrossing = static_cast<double>(distance(target, current));
            newCost += newCrossing;
            newLength += newCrossing;
        }
    }
    if (interrupted(options, search) || newCost > oldCost || newLength > oldLength)
        return;
    for (std::size_t index = begin; index < end; ++index) {
        steps[index].incomingPath = std::move(replacement[index - begin]);
        steps[index].entry = crossings[index - begin].first;
        steps[index].exit = crossings[index - begin].second;
    }
    suffix = std::move(replacement.back());
}

} // namespace

void refinePortalRoute(const MultiDomainGraph& graph,
                       const QueryOptions& options,
                       DomainRouteSearchResult& search) {
    if (!search)
        return;
    const auto& steps = search.route.steps;
    std::size_t begin{};
    while (begin < steps.size()) {
        if (interrupted(options, search))
            return;
        if (!graph.orientations()[steps[begin].orientation].transition->portal) {
            ++begin;
            continue;
        }
        std::size_t end = begin + 1;
        while (end < steps.size()
               && graph.orientations()[steps[end].orientation].transition->portal)
            ++end;
        refineRun(graph, options, search, begin, end);
        if (!search)
            return;
        begin = end;
    }
}

} // namespace beyond_the_stars::multi_domain_detail
