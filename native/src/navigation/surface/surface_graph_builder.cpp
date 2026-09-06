#include <beyond_the_stars/navigation/foundation/hash_mix.h>
#include <beyond_the_stars/navigation/foundation/math_constants.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/surface/surface_geometry.h>
#include <beyond_the_stars/navigation/surface/surface_graph.h>
#include <beyond_the_stars/navigation/surface/surface_graph_builder.h>
#include <beyond_the_stars/navigation/surface/surface_navigation_provider.h>
#include <beyond_the_stars/world/geometry/geometry_provider.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace beyond_the_stars::surface_detail {
namespace {

struct CellKey {
    std::int64_t x{};
    std::int64_t y{};
    std::int64_t z{};
    constexpr bool operator==(const CellKey&) const noexcept = default;
};

struct EdgeKey {
    std::size_t first{};
    std::size_t second{};
    constexpr bool operator==(const EdgeKey&) const noexcept = default;
};

struct CellKeyHash {
    std::size_t operator()(CellKey cell) const noexcept {
        return static_cast<std::size_t>(
            foundation_detail::mixHash64(static_cast<std::uint64_t>(cell.x))
            ^ (foundation_detail::mixHash64(static_cast<std::uint64_t>(cell.y)) << 1U)
            ^ (foundation_detail::mixHash64(static_cast<std::uint64_t>(cell.z)) << 7U));
    }
};

struct EdgeKeyHash {
    std::size_t operator()(EdgeKey edge) const noexcept {
        return static_cast<std::size_t>(foundation_detail::mixHash64(edge.first)
                                        ^ (foundation_detail::mixHash64(edge.second) << 1U));
    }
};

std::optional<CellKey> cellFor(Vec3 point, float tolerance) noexcept {
    constexpr double limit = static_cast<double>(std::numeric_limits<std::int64_t>::max()) / 2.0;
    const double preciseTolerance = static_cast<double>(tolerance);
    const std::array<double, 3> scaled{static_cast<double>(point.x) / preciseTolerance,
                                       static_cast<double>(point.y) / preciseTolerance,
                                       static_cast<double>(point.z) / preciseTolerance};
    if (!std::isfinite(scaled[0]) || !std::isfinite(scaled[1]) || !std::isfinite(scaled[2])
        || std::abs(scaled[0]) > limit || std::abs(scaled[1]) > limit
        || std::abs(scaled[2]) > limit) {
        return std::nullopt;
    }
    return CellKey{static_cast<std::int64_t>(std::floor(scaled[0])),
                   static_cast<std::int64_t>(std::floor(scaled[1])),
                   static_cast<std::int64_t>(std::floor(scaled[2]))};
}

class VertexWelder final {
public:
    explicit VertexWelder(float tolerance)
        : tolerance_(tolerance), toleranceSquared_(tolerance * tolerance) {}

    [[nodiscard]] Vec3 vertex(std::size_t index) const noexcept {
        return vertices_[index];
    }

    [[nodiscard]] std::optional<std::size_t> add(Vec3 point) {
        const auto cell = cellFor(point, tolerance_);
        if (!cell)
            return std::nullopt;
        for (std::int64_t x = -1; x <= 1; ++x) {
            for (std::int64_t y = -1; y <= 1; ++y) {
                for (std::int64_t z = -1; z <= 1; ++z) {
                    const CellKey neighbour{cell->x + x, cell->y + y, cell->z + z};
                    const auto bucket = cells_.find(neighbour);
                    if (bucket == cells_.end())
                        continue;
                    for (const std::size_t vertex : bucket->second) {
                        if (distanceSquared(vertices_[vertex], point) <= toleranceSquared_) {
                            return vertex;
                        }
                    }
                }
            }
        }

        const std::size_t id = vertices_.size();
        vertices_.push_back(point);
        cells_[*cell].push_back(id);
        return id;
    }

private:
    float tolerance_{};
    float toleranceSquared_{};
    std::vector<Vec3> vertices_;
    std::unordered_map<CellKey, std::vector<std::size_t>, CellKeyHash> cells_;
};

EdgeKey makeEdgeKey(std::size_t first, std::size_t second) noexcept {
    if (second < first)
        std::swap(first, second);
    return {first, second};
}

std::optional<std::uint8_t> localEdge(const Triangle& triangle, Vec3 a, Vec3 b) {
    const std::array vertices{triangle.a, triangle.b, triangle.c};
    for (std::size_t edge = 0; edge < vertices.size(); ++edge) {
        const auto first = vertices[edge], second = vertices[(edge + 1U) % vertices.size()];
        if ((first == a && second == b) || (first == b && second == a))
            return static_cast<std::uint8_t>(edge);
    }
    return std::nullopt;
}

SurfaceGraphBuildOutput
failure(SurfaceBuildStatus status, std::size_t patches, std::size_t edges, std::string message) {
    return {{status, patches, edges, std::move(message)}, {}};
}

} // namespace

SurfaceGraphBuildOutput SurfaceGraphBuilder::build(const GeometryProvider& geometry,
                                                   const SurfaceBuildSettings& settings) {
    SurfaceGraph graph;
    graph.settings = settings;
    bool exceeded{};
    bool invalid{};
    visitGeometryTriangles(geometry, [&](const Triangle& triangle) {
        if (exceeded || invalid)
            return;
        if (graph.patches.size() >= settings.maximumTriangles) {
            exceeded = true;
            return;
        }
        if (!triangle.a.finite() || !triangle.b.finite() || !triangle.c.finite()) {
            invalid = true;
            return;
        }
        const Vec3 normal = triangle.normal();
        const Vec3 center = (triangle.a + triangle.b + triangle.c) / 3.0F;
        if (!normal.finite() || !center.finite() || normal.lengthSquared() < 0.99F) {
            invalid = true;
            return;
        }
        graph.patches.push_back({static_cast<SurfacePatchId>(graph.patches.size() + 1U),
                                 triangle,
                                 center,
                                 normal,
                                 {},
                                 true});
    });

    if (exceeded) {
        return failure(SurfaceBuildStatus::budgetExceeded,
                       graph.patches.size(),
                       0,
                       "surface triangle budget exceeded");
    }
    if (invalid || graph.patches.empty()) {
        return failure(SurfaceBuildStatus::invalidInput,
                       graph.patches.size(),
                       0,
                       invalid ? "surface geometry contains an invalid triangle"
                               : "surface geometry is empty");
    }

    std::unordered_map<EdgeKey, std::vector<std::size_t>, EdgeKeyHash> edges;
    edges.reserve(graph.patches.size() * 3U);
    VertexWelder welder(settings.edgeWeldTolerance);
    for (std::size_t index = 0; index < graph.patches.size(); ++index) {
        auto& patch = graph.patches[index];
        const auto a = welder.add(patch.triangle.a);
        const auto b = welder.add(patch.triangle.b);
        const auto c = welder.add(patch.triangle.c);
        if (!a || !b || !c) {
            return failure(SurfaceBuildStatus::invalidInput,
                           graph.patches.size(),
                           0,
                           "surface coordinates exceed weld quantization range");
        }
        if (*a == *b || *b == *c || *c == *a) {
            return failure(SurfaceBuildStatus::invalidInput,
                           graph.patches.size(),
                           0,
                           "surface edge collapses within weld tolerance");
        }
        // Topological welding must also weld the geometry. Otherwise an alleged shared edge
        // still contains a gap, making any route-support certificate dishonest.
        patch.triangle = {welder.vertex(*a), welder.vertex(*b), welder.vertex(*c)};
        patch.normal = patch.triangle.normal();
        patch.center = (patch.triangle.a + patch.triangle.b + patch.triangle.c) / 3.0F;
        if (!patch.normal.finite() || patch.normal.lengthSquared() < 0.99F)
            return failure(SurfaceBuildStatus::invalidInput,
                           graph.patches.size(),
                           0,
                           "surface triangle degenerates after welding");
        edges[makeEdgeKey(*a, *b)].push_back(index);
        edges[makeEdgeKey(*b, *c)].push_back(index);
        edges[makeEdgeKey(*c, *a)].push_back(index);
    }

    const float maximumAngleRadians = math::radians(settings.maximumNormalAngleDegrees);
    for (const auto& [key, owners] : edges) {
        for (std::size_t first = 0; first < owners.size(); ++first) {
            for (std::size_t second = first + 1; second < owners.size(); ++second) {
                const std::size_t a = owners[first];
                const std::size_t b = owners[second];
                if (a == b
                    || surfaceNormalAngle(graph.patches[a].normal, graph.patches[b].normal)
                           > maximumAngleRadians + 1.0e-6F) {
                    continue;
                }
                if (graph.edgeCount >= settings.maximumEdges) {
                    return failure(SurfaceBuildStatus::budgetExceeded,
                                   graph.patches.size(),
                                   graph.edgeCount,
                                   "surface edge budget exceeded");
                }
                const auto edgeA = localEdge(
                    graph.patches[a].triangle, welder.vertex(key.first), welder.vertex(key.second));
                const auto edgeB = localEdge(
                    graph.patches[b].triangle, welder.vertex(key.first), welder.vertex(key.second));
                if (!edgeA || !edgeB)
                    return failure(SurfaceBuildStatus::invalidInput,
                                   graph.patches.size(),
                                   graph.edgeCount,
                                   "surface adjacency has no matching geometric edge");
                graph.patches[a].neighbours.push_back({b, *edgeA});
                graph.patches[b].neighbours.push_back({a, *edgeB});
                ++graph.edgeCount;
            }
        }
    }

    graph.bounds = graph.patches.front().triangle.bounds();
    for (SurfacePatch& patch : graph.patches) {
        std::ranges::sort(patch.neighbours, {}, &SurfacePortal::patch);
        const Aabb patchBounds = patch.triangle.bounds();
        graph.bounds.min = {std::min(graph.bounds.min.x, patchBounds.min.x),
                            std::min(graph.bounds.min.y, patchBounds.min.y),
                            std::min(graph.bounds.min.z, patchBounds.min.z)};
        graph.bounds.max = {std::max(graph.bounds.max.x, patchBounds.max.x),
                            std::max(graph.bounds.max.y, patchBounds.max.y),
                            std::max(graph.bounds.max.z, patchBounds.max.z)};
    }
    graph.bounds = graph.bounds.expanded(settings.maximumProjectionDistance);

    const SurfaceBuildResult result{
        SurfaceBuildStatus::success, graph.patches.size(), graph.edgeCount, {}};
    return {result, std::move(graph)};
}

} // namespace beyond_the_stars::surface_detail
