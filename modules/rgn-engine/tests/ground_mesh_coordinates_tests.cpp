#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/navigation/ground/query/ground_query_bounds.h>
#include <rgn/navigation/ground/query/ground_query_mesh.h>
#include <rgn/navigation/ground/query/ground_query_tile_polygons.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/world/geometry/triangle_soup.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <ground_builder.h>
#include <ground_builder_allocation.h>
#include <ground_builder_mesh_detail_geometry.h>
#include <ground_builder_mesh_internal.h>
#include <iostream>
#include <limits>
#include <vector>

namespace {
using namespace rgnGroundBuildMeshInternal;
bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}
using Point = std::array<int, 4>;
bool detailEdgeSamples() {
    using rgnGroundBuildDetailGeometry::edgeSampleCount;
    bool ok = true;
    std::size_t ordinary{};
    for (int x = -32; x <= 32; ++x)
        for (int z = -32; z <= 32; ++z)
            for (float spacing : {.25F, 1.F, 3.F, 7.F})
                for (int limit : {1, 2, 7, 31}) {
                    const float dx = static_cast<float>(x), dz = static_cast<float>(z);
                    const int original =
                        1 + static_cast<int>(std::floor(std::sqrt(dx * dx + dz * dz) / spacing));
                    ok &= require(edgeSampleCount(dx, dz, spacing, limit)
                                      == std::min(original, limit),
                                  "ordinary edge counts preserve the exact legacy result");
                    ++ordinary;
                }
    const float largest = std::numeric_limits<float>::max();
    const float tiny = std::numeric_limits<float>::denorm_min();
    for (int sign : {-1, 1}) {
        const float direction = static_cast<float>(sign);
        ok &= require(edgeSampleCount(direction * largest, 0, largest, 31) == 2
                          && edgeSampleCount(direction * largest, largest, largest, 31) == 2,
                      "overflowed squared lengths preserve the finite scaled distance");
        ok &= require(edgeSampleCount(direction * tiny, 0, tiny, 31) == 2
                          && edgeSampleCount(direction * 3 * tiny, 4 * tiny, tiny, 31) == 6,
                      "underflowed squared lengths retain exact axis and Pythagorean counts");
        ok &= require(edgeSampleCount(direction * largest, largest, tiny, 31) == 31,
                      "division overflow caps before the integer conversion");
    }
    ok &= require(edgeSampleCount(2147483648.F, 0, 1, std::numeric_limits<int>::max())
                      == std::numeric_limits<int>::max(),
                  "the count increment cannot overflow int32");
    for (float value : {std::numeric_limits<float>::infinity(),
                        -std::numeric_limits<float>::infinity(),
                        std::numeric_limits<float>::quiet_NaN()})
        ok &= require(!edgeSampleCount(value, 1, 1, 31) && !edgeSampleCount(1, value, 1, 31)
                          && !edgeSampleCount(1, 1, value, 31),
                      "nonfinite inputs refuse before a cast");
    ok &= require(!edgeSampleCount(1, 1, 0, 31) && !edgeSampleCount(1, 1, -1, 31)
                      && !edgeSampleCount(1, 1, 1, 0) && !edgeSampleCount(1, 1, 1, -1),
                  "missing spacing/capacity is an explicit refusal");
    std::cout << "detail edge count: " << ordinary
              << " ordinary comparisons, range/refusal controls\n";
    return ok;
}
bool measures() {
    bool ok = true;
    for (int width : {1, 46340, 46341, 65535, std::numeric_limits<int>::max()}) {
        for (int height : {1, 46340, 46341, 65535, std::numeric_limits<int>::max()}) {
            const Point a{0, 0, 0, 0}, b{0, 0, height, 0}, c{width, 0, 0, 0};
            const auto expected = static_cast<std::int64_t>(width) * height;
            ok &= require(area2(a.data(), b.data(), c.data()) == -expected
                              && area2(a.data(), c.data(), b.data()) == expected,
                          "exact orientation on the complete nonnegative int32 grid");
            ok &= require(distanceSquaredXZ(b.data(), c.data())
                              == static_cast<std::int64_t>(width) * width
                                     + static_cast<std::int64_t>(height) * height,
                          "squared diagonals must not wrap at int32 limits");
            ok &= require(left(a.data(), b.data(), c.data()) && !left(a.data(), c.data(), b.data()),
                          "orientation signs are invariant at large coordinates");
        }
    }
    return ok;
}
std::vector<int> triangulation(const std::vector<Point>& points) {
    // Flatten explicitly: contiguous array<Point> layout is not the pointer
    // arithmetic contract of a single flat int array across subarrays.
    std::vector<int> flat;
    for (const auto& point : points)
        flat.insert(flat.end(), point.begin(), point.end());
    std::vector<int> indices(points.size());
    for (std::size_t i = 0; i < indices.size(); ++i)
        indices[i] = static_cast<int>(i);
    std::vector<int> triangles(3 * points.size());
    const int count =
        triangulate(static_cast<int>(points.size()), flat.data(), indices.data(), triangles.data());
    if (count != static_cast<int>(points.size()) - 2)
        return {};
    triangles.resize(static_cast<std::size_t>(count) * 3);
    return triangles;
}
bool triangulationContracts() {
    bool ok = true;
    const std::vector<Point> base{
        {0, 0, 0, 0}, {0, 0, 2, 0}, {1, 0, 2, 0}, {1, 0, 1, 0}, {2, 0, 1, 0}, {2, 0, 0, 0}};
    for (int symmetry = 0; symmetry < 8; ++symmetry) {
        auto shape = base;
        for (auto& point : shape) {
            if (symmetry & 1)
                point[0] = 2 - point[0];
            if (symmetry & 2)
                point[2] = 2 - point[2];
            if (symmetry & 4)
                std::swap(point[0], point[2]);
        }
        const bool reflected = static_cast<bool>(symmetry & 1) ^ static_cast<bool>(symmetry & 2)
                               ^ static_cast<bool>(symmetry & 4);
        if (reflected)
            std::reverse(shape.begin(), shape.end());
        const auto original = triangulation(shape);
        if (!require(!original.empty(), "small concave triangulation control"))
            return false;
        for (int scale : {1, 23170, 23171, 32767}) {
            for (int origin : {0, std::numeric_limits<int>::max() - 65534}) {
                auto points = shape;
                for (auto& point : points) {
                    point[0] = origin + point[0] * scale;
                    point[2] = origin + point[2] * scale;
                }
                const auto triangles = triangulation(points);
                ok &= require(triangles == original,
                              "uniform scale/translation preserve exact ear order");
                std::int64_t twiceArea = 0;
                for (std::size_t i = 0; i < triangles.size(); i += 3) {
                    const auto& a = points[static_cast<std::size_t>(triangles[i])];
                    const auto& b = points[static_cast<std::size_t>(triangles[i + 1])];
                    const auto& c = points[static_cast<std::size_t>(triangles[i + 2])];
                    const auto signedArea = area2(a.data(), b.data(), c.data());
                    ok &= require(signedArea < 0, "triangle winding must remain clockwise");
                    twiceArea += signedArea;
                }
                ok &= require(twiceArea == -6 * static_cast<std::int64_t>(scale) * scale,
                              "triangulation covers the three-square concave shape exactly");
            }
        }
    }
    return ok;
}
bool merging() {
    bool ok = true;
    for (int side : {1, 32767, 46340, 46341, 65535}) {
        const auto s = static_cast<unsigned short>(side);
        const std::array<unsigned short, 12> vertices{0, 0, 0, 0, 0, s, s, 0, s, s, 0, 0};
        std::array<unsigned short, 12> polygons;
        polygons.fill(RGN_GROUND_BUILD_MESH_NULL_IDX);
        polygons[0] = 0;
        polygons[1] = 1;
        polygons[2] = 2;
        polygons[6] = 0;
        polygons[7] = 2;
        polygons[8] = 3;
        int ea = -1, eb = -1;
        const auto value =
            getPolyMergeValue(polygons.data(), polygons.data() + 6, vertices.data(), ea, eb, 6);
        const auto expected = 2 * static_cast<std::int64_t>(side) * side;
        const auto best = findBestPolyMerge(polygons.data(), 2, vertices.data(), 6);
        ok &= require(value == expected && best.value == expected && best.first == 0
                          && best.second == 1 && ea >= 0 && eb >= 0,
                      "convex merging keeps the full squared-edge score");
    }
    return ok;
}
struct ContourFixture final {
    std::vector<int> points;
    rgnGroundBuildContour contour{};
    rgnGroundBuildContourSet contours;
    explicit ContourFixture(int side = 4)
        : points{0, 1, 0, 0, 0, 1, side, 0, side, 1, side, 0, side, 1, 0, 0} {
        contour.verts = points.data();
        contour.nverts = 4;
        contour.reg = 1;
        contour.area = RGN_GROUND_BUILD_WALKABLE_AREA;
        contours.conts = &contour;
        contours.nconts = 1;
        contours.cs = contours.ch = 1;
        contours.width = contours.height = side;
        contours.bmax[0] = contours.bmax[2] = static_cast<float>(side);
        contours.bmax[1] = 4;
    }
    ~ContourFixture() {
        contours.conts = nullptr;
        contours.nconts = 0;
    }
    ContourFixture(const ContourFixture&) = delete;
    ContourFixture& operator=(const ContourFixture&) = delete;
    ContourFixture(ContourFixture&&) = delete;
    ContourFixture& operator=(ContourFixture&&) = delete;
};
int allocationCalls{};
void* reject(std::size_t, rgnGroundBuildAllocHint) {
    ++allocationCalls;
    return nullptr;
}
struct RejectAllocations final {
    RejectAllocations() {
        allocationCalls = 0;
        rgnGroundBuildAllocSetCustom(reject, nullptr);
    }
    ~RejectAllocations() {
        rgnGroundBuildAllocSetCustom(nullptr, nullptr);
    }
    RejectAllocations(const RejectAllocations&) = delete;
    RejectAllocations& operator=(const RejectAllocations&) = delete;
    RejectAllocations(RejectAllocations&&) = delete;
    RejectAllocations& operator=(RejectAllocations&&) = delete;
};
bool encoding() {
    bool ok = true;
    rgnGroundBuildContext context;
    for (int side : {1, 46340, 46341, 65535}) {
        ContourFixture fixture(side);
        for (int verticesPerPolygon : {3, 6}) {
            rgnGroundBuildPolyMesh mesh;
            ok &= require(
                rgnGroundBuildBuildPolyMesh(&context, fixture.contours, verticesPerPolygon, mesh)
                    && mesh.nverts == 4 && mesh.npolys == (verticesPerPolygon == 3 ? 2 : 1),
                "last encodable coordinates build without integer overflow");
        }
    }
    for (int axis = 0; axis < 3; ++axis) {
        for (int bad :
             {-1, 65536, std::numeric_limits<int>::min(), std::numeric_limits<int>::max()}) {
            ContourFixture fixture;
            fixture.points[static_cast<std::size_t>(axis)] = bad;
            rgnGroundBuildPolyMesh mesh;
            mesh.bmin[0] = 19;
            RejectAllocations rejectAllocations;
            ok &= require(!prepareMeshInput(fixture.contours)
                              && !rgnGroundBuildBuildPolyMesh(&context, fixture.contours, 6, mesh)
                              && allocationCalls == 0 && mesh.bmin[0] == 19 && mesh.verts == nullptr
                              && mesh.nverts == 0,
                          "unencodable active coordinate refuses before allocation/mutation");
        }
    }
    ContourFixture counts;
    counts.contour.nverts = 65533;
    counts.points.resize(std::size_t{65533} * 4);
    counts.contour.verts = counts.points.data();
    const auto limit = prepareMeshInput(counts.contours);
    ok &= require(limit && limit->vertices == 65533 && limit->triangles == 65531,
                  "historical input-vertex boundary preserved");
    for (int bad : {-1, 65534, std::numeric_limits<int>::max()}) {
        counts.contour.nverts = bad;
        ok &= require(!prepareMeshInput(counts.contours), "invalid count refuses before reading");
    }
    counts.contour.nverts = 2;
    counts.contour.verts = nullptr;
    ok &= require(prepareMeshInput(counts.contours).has_value(), "ignored short contour storage");
    counts.contours.conts = nullptr;
    ok &= require(!prepareMeshInput(counts.contours), "missing contour list refuses");
    return ok;
}
bool queryBounds() {
    rgnGroundQueryMeshHeader header{};
    header.bmax[0] = 65548;
    header.bmax[1] = header.bmax[2] = 128;
    header.bvQuantFactor = 1;
    rgnGroundQueryMeshTile tile{};
    tile.header = &header;
    const std::array<float, 3> minimum{2, 0, 1}, maximum{4, 2, 3};
    std::array<unsigned short, 3> lower{}, upper{};
    bool ok = require(rgnGroundQueryTryQuantizeTileBounds(
                          &tile, minimum.data(), maximum.data(), lower.data(), upper.data())
                          && lower == std::array<unsigned short, 3>{2, 0, 0}
                          && upper == std::array<unsigned short, 3>{5, 3, 5},
                      "ordinary BV rounding and parity preserved");
    for (int axis = 0; axis < 3; ++axis) {
        header.bmax[axis] = 65548;
        auto large = maximum;
        large[static_cast<std::size_t>(axis)] = 65536;
        lower.fill(19);
        upper.fill(23);
        ok &= require(!rgnGroundQueryTryQuantizeTileBounds(
                          &tile, minimum.data(), large.data(), lower.data(), upper.data())
                          && lower == std::array<unsigned short, 3>{19, 19, 19}
                          && upper == std::array<unsigned short, 3>{23, 23, 23},
                      "unsupported BV box refuses without wrapping or partial output");
    }
    header.polyCount = header.detailMeshCount = 2;
    header.vertCount = 3;
    header.detailVertCount = 1;
    header.offMeshBase = 2;
    tile.salt = 1;
    header.bvNodeCount = 3;
    std::array<rgnGroundQueryPoly, 2> polygons{};
    for (auto& polygon : polygons) {
        polygon.vertCount = 3;
        polygon.verts[0] = 0;
        polygon.verts[1] = 1;
        polygon.verts[2] = 2;
    }
    std::array<float, 9> vertices{65520, 0, 0, 65530, 0, 0, 65520, 0, 10};
    std::array<float, 3> detailVertices{65522, 100, 2};
    std::array<rgnGroundQueryPolyDetail, 2> details{};
    for (auto& detail : details)
        detail.vertCount = 1;
    std::array<rgnGroundQueryBVNode, 3> nodes{};
    for (auto& node : nodes) {
        node.bmin[0] = 65520;
        node.bmax[0] = 65530;
        node.bmax[1] = 100;
        node.bmax[2] = 10;
    }
    nodes[0].i = -3;
    nodes[1].i = 0;
    nodes[2].i = 1;
    tile.polys = polygons.data();
    tile.verts = vertices.data();
    tile.detailMeshes = details.data();
    tile.detailVerts = detailVertices.data();
    for (bool accelerated : {false, true}) {
        tile.bvTree = accelerated ? nodes.data() : nullptr;
        for (float high : {65526.F, 65536.F}) {
            const std::array<float, 3> queryMin{65521, 99, 1}, queryMax{high, 101, 3};
            int calls = 0;
            auto collect = [&](rgnGroundQueryPolyRef, const rgnGroundQueryPoly*) {
                ++calls;
                return true;
            };
            rgnGroundQueryVisitTilePolygons(&tile, 256, queryMin.data(), queryMax.data(), collect);
            ok &= require(calls == 2, "BV/linear/unencodable visits retain detail height extrema");
            calls = 0;
            auto stop = [&](rgnGroundQueryPolyRef, const rgnGroundQueryPoly*) {
                ++calls;
                return false;
            };
            rgnGroundQueryVisitTilePolygons(&tile, 256, queryMin.data(), queryMax.data(), stop);
            ok &= require(calls == 1, "visitor refusal still stops immediately");
        }
    }
    return ok;
}
rgn::TriangleSoup floor(float x, float y, float width, float depth, float z) {
    const rgn::Vec3 a{x, y, z}, b{x + width, y, z}, c{x + width, y + depth, z}, d{x, y + depth, z};
    return rgn::TriangleSoup({{a, b, c}, {a, c, d}});
}
bool scaledDetailPublication() {
    bool ok = true;
    int builds{};
    for (float scale : {1.F, 1e10F, 1e20F})
        for (float shift : {-17.F, 0.F, 31.F})
            for (auto partition : {rgn::GroundRegionPartitioning::watershed,
                                   rgn::GroundRegionPartitioning::monotone,
                                   rgn::GroundRegionPartitioning::layers}) {
                rgn::GroundBuildSettings settings;
                settings.cellSize = settings.cellHeight = settings.agentHeight = scale;
                settings.agentRadius = 0;
                settings.minimumRegionSize = settings.mergedRegionSize = 0;
                settings.maximumGeneratedLinks = settings.maximumInspectionCells = 0;
                settings.maximumEdgeLength = 0;
                settings.regionPartitioning = partition;
                const float origin = shift * scale;
                rgn::GroundNavigationProvider provider;
                const auto result = provider.build(
                    floor(origin, origin, 12 * scale, 12 * scale, scale),
                    {{origin, origin, 0}, {origin + 12 * scale, origin + 12 * scale, 16 * scale}},
                    settings);
                ok &= require(settings.detailSampleDistance > 0 && result
                                  && result.field.polygonCount > 0,
                              "enabled detail sampling builds finite large-scale source geometry");
                ++builds;
            }
    std::cout << "detail scaled publication: " << builds << " builds\n";
    return ok;
}
bool publication() {
    using namespace rgn;
    bool ok = true;
    int refusals = 0, sparse = 0, boundary = 0;
    for (auto mode : {GroundRegionPartitioning::watershed,
                      GroundRegionPartitioning::monotone,
                      GroundRegionPartitioning::layers}) {
        for (float scale : {.25F, 4.F}) {
            for (bool swapAxes : {false, true}) {
                GroundBuildSettings settings;
                settings.cellSize = settings.cellHeight = settings.agentHeight = scale;
                settings.agentRadius = 0;
                settings.minimumRegionSize = settings.mergedRegionSize = 0;
                settings.maximumEdgeLength = settings.detailSampleDistance = 0;
                settings.maximumGeneratedLinks = settings.maximumInspectionCells = 0;
                settings.maximumCellCount = std::size_t{65548} * 16;
                settings.regionPartitioning = mode;
                const float x = -17 * scale, y = 31 * scale, z = 5 * scale;
                const Aabb bounds{{x, y, z - scale},
                                  {x + (swapAxes ? 16.F : 65548.F) * scale,
                                   y + (swapAxes ? 65548.F : 16.F) * scale,
                                   z + 4 * scale}};
                GroundNavigationProvider provider;
                ok &= require(static_cast<bool>(provider.build(
                                  floor(x, y, 16 * scale, 16 * scale, z), bounds, settings)),
                              "large sparse raster is valid when active geometry is encodable");
                ++sparse;
                const float boundaryX = x + (swapAxes ? 0.F : 65520.F) * scale;
                const float boundaryY = y + (swapAxes ? 65520.F : 0.F) * scale;
                if (!require(static_cast<bool>(provider.build(
                                 floor(boundaryX, boundaryY, 12 * scale, 12 * scale, z),
                                 bounds,
                                 settings)),
                             "far active coordinates within uint16 remain publishable"))
                    return false;
                ++boundary;
                const auto revision = provider.revision();
                const auto polygons = provider.field().polygonCount;
                const auto rejected = provider.build(floor(x + (swapAxes ? 0.F : 65536.F) * scale,
                                                           y + (swapAxes ? 65536.F : 0.F) * scale,
                                                           (swapAxes ? 16.F : 12.F) * scale,
                                                           (swapAxes ? 12.F : 16.F) * scale,
                                                           z),
                                                     bounds,
                                                     settings);
                ok &= require(rejected.status == GroundBuildStatus::navigationMeshFailure
                                  && provider.revision() == revision
                                  && provider.field().polygonCount == polygons,
                              "wrapped geometry must refuse without replacing published state");
                if (!rejected)
                    ++refusals;
                ok &= require(static_cast<bool>(provider.findPath(
                                  {boundaryX + 4 * scale, boundaryY + 4 * scale, z},
                                  {boundaryX + 8 * scale, boundaryY + 8 * scale, z})),
                              "old admitted route survives encoding refusal");
                ok &= require(static_cast<bool>(provider.findPath(
                                  {boundaryX + 8 * scale, boundaryY + 8 * scale, z},
                                  {boundaryX + 4 * scale, boundaryY + 4 * scale, z})),
                              "retained boundary route also works in reverse");
                const auto outside =
                    provider.findPath({boundaryX + (swapAxes ? 6.F : 24.F) * scale,
                                       boundaryY + (swapAxes ? 24.F : 6.F) * scale,
                                       z},
                                      {boundaryX + 6 * scale, boundaryY + 6 * scale, z});
                ok &= require(outside.status == PathStatus::noPath,
                              "unencodable query boxes must not enlarge physical projection");
            }
        }
    }
    std::cout << "public coordinate contract: " << sparse << " sparse admissions, " << boundary
              << " boundary admissions, " << refusals << " refused wrapped candidates\n";
    return ok;
}
} // namespace
int main() {
    bool ok = measures();
    ok &= detailEdgeSamples();
    ok &= triangulationContracts();
    ok &= merging();
    ok &= encoding();
    ok &= queryBounds();
    ok &= publication();
    ok &= scaledDetailPublication();
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
