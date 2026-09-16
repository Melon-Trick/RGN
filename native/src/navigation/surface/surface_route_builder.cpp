#include <beyond_the_stars/navigation/foundation/memory/budget_allocator.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/surface/surface_geometry.h>
#include <beyond_the_stars/navigation/surface/surface_graph.h>
#include <beyond_the_stars/navigation/surface/surface_route_builder.h>
#include <beyond_the_stars/planning/core/navigation_corridor.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_interruption.h>
#include <beyond_the_stars/planning/core/query_options.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <memory>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace beyond_the_stars::surface_detail {
namespace {

struct Point {
    double x{}, y{};
    Point operator+(Point b) const {
        return {x + b.x, y + b.y};
    }
    Point operator-(Point b) const {
        return {x - b.x, y - b.y};
    }
    Point operator*(double scale) const {
        return {x * scale, y * scale};
    }
    bool operator==(const Point&) const = default;
};
double cross2(Point a, Point b) {
    return a.x * b.y - a.y * b.x;
}
double dot2(Point a, Point b) {
    return a.x * b.x + a.y * b.y;
}
double side(Point a, Point b, Point c) {
    return cross2(b - a, c - a);
}
double dot3(Vec3 a, Vec3 b) {
    return static_cast<double>(a.x) * static_cast<double>(b.x)
           + static_cast<double>(a.y) * static_cast<double>(b.y)
           + static_cast<double>(a.z) * static_cast<double>(b.z);
}

struct Chart {
    std::array<Vec3, 3> vertices;
    std::array<Point, 3> points;
    std::optional<Point> vertex(Vec3 position) const {
        for (std::size_t i = 0; i < vertices.size(); ++i)
            if (vertices[i] == position)
                return points[i];
        return std::nullopt;
    }
    Point project(Vec3 position) const {
        const auto u = vertices[1] - vertices[0], v = vertices[2] - vertices[0];
        const auto offset = position - vertices[0];
        const double uu = dot3(u, u), uv = dot3(u, v), vv = dot3(v, v);
        const double denominator = uu * vv - uv * uv;
        const double a = (dot3(offset, u) * vv - dot3(offset, v) * uv) / denominator;
        const double b = (dot3(offset, v) * uu - dot3(offset, u) * uv) / denominator;
        return points[0] + (points[1] - points[0]) * a + (points[2] - points[0]) * b;
    }
};
struct Portal {
    Point left, right;
    Vec3 first, second;
    Point a, b;
};
struct Corner {
    Point point;
    std::size_t portal{};
};

std::optional<Chart> firstChart(const Triangle& triangle) {
    const Vec3 u = triangle.b - triangle.a, v = triangle.c - triangle.a;
    const double length = std::sqrt(dot3(u, u));
    if (!(length > 0))
        return std::nullopt;
    const double x = dot3(u, v) / length;
    const double heightSquared = dot3(v, v) - x * x;
    if (!(heightSquared > 0))
        return std::nullopt;
    return Chart{{triangle.a, triangle.b, triangle.c},
                 {{{0, 0}, {length, 0}, {x, std::sqrt(heightSquared)}}}};
}

std::optional<Chart>
unfold(const Chart& previous, const Triangle& next, Vec3 first, Vec3 second, Portal& portal) {
    const auto a = previous.vertex(first), b = previous.vertex(second);
    if (!a || !b)
        return std::nullopt;
    Point opposite;
    for (std::size_t i = 0; i < previous.vertices.size(); ++i)
        if (previous.vertices[i] != first && previous.vertices[i] != second)
            opposite = previous.points[i];
    const double orientation = side(*a, *b, opposite);
    if (orientation == 0)
        return std::nullopt;
    portal = {orientation > 0 ? *b : *a, orientation > 0 ? *a : *b, first, second, *a, *b};
    Chart result{{next.a, next.b, next.c}, {}};
    const Point delta = *b - *a;
    const double length = std::sqrt(dot2(delta, delta));
    const Vec3 edge3 = second - first;
    for (std::size_t i = 0; i < result.vertices.size(); ++i) {
        const auto vertex = result.vertices[i];
        if (vertex == first)
            result.points[i] = *a;
        else if (vertex == second)
            result.points[i] = *b;
        else {
            const Vec3 offset = vertex - first;
            const double x = dot3(offset, edge3) / length;
            const double heightSquared = dot3(offset, offset) - x * x;
            if (!(heightSquared > 0))
                return std::nullopt;
            const double height = std::sqrt(heightSquared) * (orientation > 0 ? -1 : 1);
            result.points[i] =
                *a + delta * (x / length) + Point{-delta.y, delta.x} * (height / length);
        }
    }
    return result;
}

PathStatus interruption(const QueryOptions& options) {
    return query_detail::interruptionStatus(options.execution);
}

// Funnel over ordered portals of the unfolded strip. The strip need not remain horizontal in
// world space. A corner carries its portal occurrence, so lifting cannot jump over a folded face.
PathStatus pull(std::span<const Portal> portals,
                const QueryOptions& options,
                foundation_detail::BudgetVector<Corner>& corners) {
    Point apex = portals.front().left, left = apex, right = apex;
    std::size_t leftIndex{}, rightIndex{}, work{};
    corners.push_back({apex, 0});
    for (std::size_t i = 1; i < portals.size(); ++i) {
        if (const auto status = interruption(options); status != PathStatus::success)
            return status;
        if (work++ >= options.search.maximumExpandedNodes)
            return PathStatus::budgetExceeded;
        const auto& portal = portals[i];
        if (side(apex, right, portal.right) >= 0) {
            if (apex == right || side(apex, left, portal.right) <= 0) {
                right = portal.right;
                rightIndex = i;
            } else {
                corners.push_back({left, leftIndex});
                apex = left;
                i = leftIndex;
                left = right = apex;
                leftIndex = rightIndex = i;
                continue;
            }
        }
        if (side(apex, left, portal.left) <= 0) {
            if (apex == left || side(apex, right, portal.left) >= 0) {
                left = portal.left;
                leftIndex = i;
            } else {
                corners.push_back({right, rightIndex});
                apex = right;
                i = rightIndex;
                left = right = apex;
                leftIndex = rightIndex = i;
            }
        }
    }
    corners.push_back({portals.back().left, portals.size() - 1});
    return PathStatus::success;
}

std::optional<double> crossing(Point start, Point end, const Portal& portal) {
    const Point direction = end - start, edge = portal.b - portal.a;
    const double denominator = cross2(direction, edge);
    constexpr double tolerance = 1.0e-7;
    if (std::abs(denominator)
        > tolerance * std::sqrt(dot2(direction, direction) * dot2(edge, edge))) {
        const double t = cross2(portal.a - start, edge) / denominator;
        const double u = cross2(portal.a - start, direction) / denominator;
        if (t < -tolerance || t > 1 + tolerance || u < -tolerance || u > 1 + tolerance)
            return std::nullopt;
        return std::clamp(u, 0.0, 1.0);
    }
    const double squaredLength = dot2(edge, edge);
    if (!(squaredLength > 0))
        return std::nullopt;
    // Coincident portal vertices / collinear funnel legs: use a contained endpoint, never a
    // fabricated midpoint. Consecutive zero-length face traversals are valid at shared vertices.
    for (const Point point : {start, end}) {
        const double u = dot2(point - portal.a, edge) / squaredLength;
        if (std::abs(cross2(point - portal.a, edge)) <= tolerance * squaredLength && u >= -tolerance
            && u <= 1 + tolerance)
            return std::clamp(u, 0.0, 1.0);
    }
    const double directionSquared = dot2(direction, direction);
    if (!(directionSquared > 0))
        return std::nullopt;
    const double t = dot2(portal.a - start, direction) / directionSquared;
    if (t >= 0 && t <= 1
        && std::abs(cross2(portal.a - start, direction)) <= tolerance * directionSquared)
        return 0;
    return std::nullopt;
}

} // namespace

PathResult buildSurfaceRoute(const SurfaceGraph& graph,
                             std::span<const std::size_t> chain,
                             Vec3 start,
                             Vec3 goal,
                             const QueryOptions& options,
                             foundation_detail::BudgetMemoryResource* memory) {
    if (chain.empty())
        return {PathStatus::invalidRequest, {}, "empty surface corridor"};
    if (options.postProcessing.maximumCorridorCells > 0
        && chain.size() > options.postProcessing.maximumCorridorCells)
        return {PathStatus::budgetExceeded, {}, "surface corridor cell budget exceeded"};
    auto chart = firstChart(graph.patches[chain.front()].triangle);
    if (!chart)
        return {PathStatus::noPath, {}, "degenerate surface chart"};
    const Point origin = chart->project(start);
    foundation_detail::BudgetVector<Portal> portals{memory};
    portals.reserve(chain.size() + 1);
    portals.push_back({origin, origin, start, start, origin, origin});
    for (std::size_t i = 1; i < chain.size(); ++i) {
        if (const auto status = interruption(options); status != PathStatus::success)
            return {status, {}, "surface reconstruction interrupted"};
        const auto& neighbours = graph.patches[chain[i - 1]].neighbours;
        const auto edge = std::ranges::find(neighbours, chain[i], &SurfacePortal::patch);
        if (edge == neighbours.end())
            return {PathStatus::noPath, {}, "surface corridor lost its shared edge"};
        Portal portal;
        const auto& previousTriangle = graph.patches[chain[i - 1]].triangle;
        const std::array vertices{previousTriangle.a, previousTriangle.b, previousTriangle.c};
        chart = unfold(*chart,
                       graph.patches[chain[i]].triangle,
                       vertices[edge->edge],
                       vertices[(edge->edge + 1U) % vertices.size()],
                       portal);
        if (!chart)
            return {PathStatus::noPath, {}, "surface corridor cannot be unfolded"};
        portals.push_back(portal);
    }
    const Point destination = chart->project(goal);
    portals.push_back({destination, destination, goal, goal, destination, destination});
    foundation_detail::BudgetVector<Corner> corners{memory};
    if (const auto status = pull(portals, options, corners); status != PathStatus::success)
        return {status, {}, "surface funnel interrupted or work budget exhausted"};
    Path path;
    appendUniqueSurfacePoint(path, start);
    std::size_t corner = 1;
    for (std::size_t i = 1; i + 1 < portals.size(); ++i) {
        if (const auto status = interruption(options); status != PathStatus::success)
            return {status, {}, "surface lifting interrupted"};
        while (corner < corners.size() && corners[corner].portal < i)
            ++corner;
        if (corner == corners.size())
            return {PathStatus::noPath, {}, "surface funnel omitted a portal"};
        const auto fraction =
            crossing(corners[corner - 1].point, corners[corner].point, portals[i]);
        if (!fraction)
            return {PathStatus::noPath, {}, "surface funnel crossing is not supported"};
        appendUniqueSurfacePoint(
            path, lerp(portals[i].first, portals[i].second, static_cast<float>(*fraction)));
    }
    appendUniqueSurfacePoint(path, goal);
    auto snapshot = std::make_shared<NavigationCorridorSnapshot>();
    snapshot->domain = navigation_domains::surface;
    snapshot->source = graph.source;
    snapshot->revision = graph.revision;
    snapshot->cells.reserve(chain.size());
    snapshot->triangles.reserve(chain.size());
    snapshot->vertices.reserve(chain.size() * 3);
    for (const auto index : chain) {
        if (const auto status = interruption(options); status != PathStatus::success)
            return {status, {}, "surface corridor capture interrupted"};
        const auto& patch = graph.patches[index];
        const auto vertex = snapshot->vertices.size();
        snapshot->cells.push_back({patch.id, vertex, 3, 3, snapshot->triangles.size(), 1, false});
        snapshot->vertices.insert(snapshot->vertices.end(),
                                  {patch.triangle.a, patch.triangle.b, patch.triangle.c});
        snapshot->triangles.push_back({vertex, vertex + 1, vertex + 2});
    }
    path.topology.emplace_back(0, path.points.size() - 1, std::move(snapshot));
    return {PathStatus::success, std::move(path), {}};
}

} // namespace beyond_the_stars::surface_detail
