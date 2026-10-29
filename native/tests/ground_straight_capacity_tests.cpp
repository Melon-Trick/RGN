#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/world/geometry/triangle_soup.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <set>
#include <string_view>
#include <vector>

#include "ground_query.h"
#include "ground_query_allocation.h"
#include "ground_query_mesh.h"
#include "ground_query_mesh_builder.h"
#include "ground_query_status.h"

namespace {
bool require(bool value, const char* message) {
    if (!value)
        std::cerr << message << '\n';
    return value;
}

struct Fixture final {
    rgnGroundQueryNavMesh mesh;
    rgnGroundQueryNavMeshQuery query;
    rgnGroundQueryPolyRef base{};
    float scale, origin;
    bool ready{};

    Fixture(float size, float offset) : scale(size), origin(offset) {
        const unsigned short vertices[] = {0,  0, 0, 0,  0, 4, 4,  0, 4, 4,  0, 0,
                                           8,  0, 4, 8,  0, 0, 12, 0, 4, 12, 0, 0,
                                           20, 0, 0, 20, 0, 4, 24, 0, 4, 24, 0, 0};
        constexpr unsigned short wall = 0xffff;
        const unsigned short polygons[] = {
            0, 1, 2, 3, wall, wall, 1,    wall, 3, 2, 4,  5,  0,    wall, 2,    wall,
            5, 4, 6, 7, 1,    wall, wall, wall, 8, 9, 10, 11, wall, wall, wall, wall};
        const unsigned short flags[]{1, 1, 1, 1};
        const unsigned char areas[]{0, 1, 1, 0};
        rgnGroundQueryNavMeshCreateParams params{};
        params.verts = vertices;
        params.vertCount = 12;
        params.polys = polygons;
        params.polyFlags = flags;
        params.polyAreas = areas;
        params.polyCount = 4;
        params.nvp = 4;
        params.bmin[0] = origin;
        params.bmin[1] = 3 * scale;
        params.bmin[2] = -origin;
        params.bmax[0] = origin + 24 * scale;
        params.bmax[1] = 5 * scale;
        params.bmax[2] = -origin + 4 * scale;
        params.walkableHeight = scale;
        params.cs = params.ch = scale;
        unsigned char* data = nullptr;
        int bytes{};
        if (rgnGroundQueryCreateNavMeshData(&params, &data, &bytes)
            != RGN_GROUND_QUERY_NAVMESH_DATA_SUCCESS)
            return;
        if (rgnGroundQueryStatusFailed(mesh.init(data, bytes, RGN_GROUND_QUERY_TILE_FREE_DATA))) {
            rgnGroundQueryFree(data);
            return;
        }
        if (rgnGroundQueryStatusFailed(query.init(&mesh, 128)))
            return;
        const rgnGroundQueryNavMesh& borrowed = mesh;
        base = mesh.getPolyRefBase(borrowed.getTile(0));
        ready = true;
    }

    [[nodiscard]] std::array<float, 3> point(float x) const {
        return {origin + x * scale, 3 * scale, -origin + 2 * scale};
    }
};

struct Route {
    std::array<rgnGroundQueryPolyRef, 3> polygons{};
    int count{};
    std::array<float, 3> start{}, end{};
    bool partial{};
};

Route route(const Fixture& fixture, int kind, bool reverse) {
    Route result;
    result.polygons = {fixture.base, fixture.base + 1, fixture.base + (kind == 2 ? 3 : 2)};
    result.count = kind == 0 || kind == 3 ? 1 : 3;
    result.start = fixture.point(1);
    result.end = fixture.point(kind == 0 ? 3.F : kind == 1 ? 11.F : kind == 2 ? 23.F : 1.F);
    result.partial = kind == 2;
    if (reverse && !result.partial) {
        std::swap(result.start, result.end);
        std::reverse(result.polygons.begin(), result.polygons.begin() + result.count);
    }
    return result;
}

struct Output {
    static constexpr float marker = -123456.F;
    static constexpr unsigned char flagMarker = 0xf3;
    static constexpr auto referenceMarker = std::numeric_limits<rgnGroundQueryPolyRef>::max();
    std::vector<float> points;
    std::vector<unsigned char> flags;
    std::vector<rgnGroundQueryPolyRef> references;
    int count{};
    rgnGroundQueryStatus status{};

    explicit Output(int capacity)
        : points(static_cast<std::size_t>(capacity + 2) * 3, marker),
          flags(static_cast<std::size_t>(capacity + 2), flagMarker),
          references(static_cast<std::size_t>(capacity + 2), referenceMarker) {}

    [[nodiscard]] bool guards() const {
        return std::all_of(points.begin(), points.begin() + 3, [](float x) { return x == marker; })
               && std::all_of(points.end() - 3, points.end(), [](float x) { return x == marker; })
               && flags.front() == flagMarker && flags.back() == flagMarker
               && references.front() == referenceMarker && references.back() == referenceMarker;
    }
};

Output query(Fixture& fixture, const Route& input, int capacity, int options, unsigned outputs) {
    Output result(capacity);
    result.status =
        fixture.query.findStraightPath(input.start.data(),
                                       input.end.data(),
                                       input.polygons.data(),
                                       input.count,
                                       result.points.data() + 3,
                                       outputs & 1U ? result.flags.data() + 1 : nullptr,
                                       outputs & 2U ? result.references.data() + 1 : nullptr,
                                       &result.count,
                                       capacity,
                                       options);
    return result;
}

bool nearEndpointOutput(const Fixture& fixture,
                        const Route& input,
                        int capacity,
                        unsigned outputs,
                        const Output& result) {
    bool valid = result.guards() && !rgnGroundQueryStatusFailed(result.status)
                 && result.count == (capacity < 2 ? 1 : 2)
                 && rgnGroundQueryStatusDetail(result.status, RGN_GROUND_QUERY_BUFFER_TOO_SMALL)
                        == (capacity < 2)
                 && std::equal(input.start.begin(), input.start.end(), result.points.begin() + 3);
    if (capacity >= 2)
        valid = valid && std::equal(input.end.begin(), input.end.end(), result.points.begin() + 6);
    if (outputs & 1U)
        valid = valid && result.flags[1] == RGN_GROUND_QUERY_STRAIGHTPATH_START
                && (capacity < 2 || result.flags[2] == RGN_GROUND_QUERY_STRAIGHTPATH_END);
    if (outputs & 2U)
        valid = valid && result.references[1] == fixture.base
                && (capacity < 2 || result.references[2] == 0);
    return valid;
}
bool nearEndpointCase(Fixture& fixture, int axis, float sign) {
    Route input;
    input.polygons[0] = fixture.base;
    input.count = 1;
    input.start = fixture.point(1);
    input.end = input.start;
    input.end[static_cast<std::size_t>(axis)] = std::nextafter(
        input.start[static_cast<std::size_t>(axis)], sign * std::numeric_limits<float>::infinity());
    for (int options : {0,
                        static_cast<int>(RGN_GROUND_QUERY_STRAIGHTPATH_AREA_CROSSINGS),
                        static_cast<int>(RGN_GROUND_QUERY_STRAIGHTPATH_ALL_CROSSINGS)})
        for (unsigned outputs = 0; outputs < 4; ++outputs)
            for (int capacity : {1, 2, 3}) {
                const auto result = query(fixture, input, capacity, options, outputs);
                if (!require(
                        nearEndpointOutput(fixture, input, capacity, outputs, result),
                        "distinct nearby endpoints must remain exact or report capacity refusal"))
                    return false;
            }
    return true;
}
bool nearEndpoints() {
    unsigned variants{};
    for (float scale : {.25F, 1.F, 4.F})
        for (float origin : {-32.F, 0.F, 17.F}) {
            Fixture fixture(scale, origin);
            if (!require(fixture.ready, "near-endpoint fixture must build"))
                return false;
            for (int axis : {0, 2})
                for (float sign : {-1.F, 1.F}) {
                    if (!nearEndpointCase(fixture, axis, sign))
                        return false;
                    ++variants;
                }
        }
    std::cout << "near_endpoint_variants=" << variants << " guarded_queries=" << variants * 36
              << '\n';
    return variants == 36;
}
bool guardedContracts() {
    bool ok = true;
    std::size_t calls{};
    for (float scale : {.25F, 4.F}) {
        for (float origin : {-32.F, 17.F}) {
            Fixture fixture(scale, origin);
            if (!require(fixture.ready, "query fixture must build"))
                return false;
            for (int kind = 0; kind < 4; ++kind) {
                for (bool reverse : {false, true}) {
                    if (kind == 2 && reverse)
                        continue;
                    const auto input = route(fixture, kind, reverse);
                    for (int options :
                         {0,
                          static_cast<int>(RGN_GROUND_QUERY_STRAIGHTPATH_AREA_CROSSINGS),
                          static_cast<int>(RGN_GROUND_QUERY_STRAIGHTPATH_ALL_CROSSINGS)}) {
                        const auto control = query(fixture, input, 16, options, 3);
                        const int expected =
                            kind == 0   ? 2
                            : kind == 3 ? 1
                            : kind == 2 ? (options ? 3 : 2)
                            : options == RGN_GROUND_QUERY_STRAIGHTPATH_ALL_CROSSINGS ? 4
                            : options                                                ? 3
                                                                                     : 2;
                        if (!require(
                                !rgnGroundQueryStatusFailed(control.status)
                                    && control.count == expected
                                    && !rgnGroundQueryStatusDetail(
                                        control.status, RGN_GROUND_QUERY_BUFFER_TOO_SMALL)
                                    && rgnGroundQueryStatusDetail(control.status,
                                                                  RGN_GROUND_QUERY_PARTIAL_RESULT)
                                           == input.partial,
                                "spare-capacity reference shape must match the explicit fixture"))
                            return false;
                        for (int capacity :
                             std::set<int>{std::max(1, expected - 1), expected, expected + 1}) {
                            for (unsigned outputs = 0; outputs < 4; ++outputs) {
                                const auto result =
                                    query(fixture, input, capacity, options, outputs);
                                ++calls;
                                const int wanted = std::min(capacity, expected);
                                bool valid =
                                    result.guards() && result.count == wanted
                                    && !rgnGroundQueryStatusFailed(result.status)
                                    && rgnGroundQueryStatusDetail(result.status,
                                                                  RGN_GROUND_QUERY_BUFFER_TOO_SMALL)
                                           == (capacity < expected)
                                    && rgnGroundQueryStatusDetail(result.status,
                                                                  RGN_GROUND_QUERY_PARTIAL_RESULT)
                                           == input.partial;
                                if (result.count >= 0 && result.count <= capacity) {
                                    valid = valid
                                            && std::equal(
                                                result.points.begin() + 3,
                                                result.points.begin() + 3
                                                    + static_cast<std::ptrdiff_t>(result.count) * 3,
                                                control.points.begin() + 3);
                                    if (outputs & 1U)
                                        valid =
                                            valid
                                            && std::equal(result.flags.begin() + 1,
                                                          result.flags.begin() + 1 + result.count,
                                                          control.flags.begin() + 1);
                                    if (outputs & 2U)
                                        valid = valid
                                                && std::equal(result.references.begin() + 1,
                                                              result.references.begin() + 1
                                                                  + result.count,
                                                              control.references.begin() + 1);
                                }
                                if (!(outputs & 1U))
                                    valid = valid
                                            && std::all_of(result.flags.begin(),
                                                           result.flags.end(),
                                                           [](unsigned char value) {
                                                               return value == Output::flagMarker;
                                                           });
                                if (!(outputs & 2U))
                                    valid =
                                        valid
                                        && std::all_of(result.references.begin(),
                                                       result.references.end(),
                                                       [](rgnGroundQueryPolyRef value) {
                                                           return value == Output::referenceMarker;
                                                       });
                                ok &= require(valid,
                                              "bounded output: exact completion, real truncation, "
                                              "metadata and guards");
                            }
                        }
                    }
                }
            }
        }
    }
    std::cout << "guarded straight-path replays: " << calls << '\n';
    return ok;
}

bool partialMemory() {
    Fixture fixture(1, 0);
    if (!fixture.ready)
        return false;
    const auto input = route(fixture, 2, false);
    std::vector<float> points(6);
    std::vector<unsigned char> flags(2);
    std::vector<rgnGroundQueryPolyRef> references(2);
    int count{};
    const auto status = fixture.query.findStraightPath(input.start.data(),
                                                       input.end.data(),
                                                       input.polygons.data(),
                                                       input.count,
                                                       points.data(),
                                                       flags.data(),
                                                       references.data(),
                                                       &count,
                                                       2,
                                                       RGN_GROUND_QUERY_STRAIGHTPATH_ALL_CROSSINGS);
    std::cout << "partial memory: count=" << count << " status=" << status << '\n';
    return count == 2 && rgnGroundQueryStatusDetail(status, RGN_GROUND_QUERY_PARTIAL_RESULT)
           && rgnGroundQueryStatusDetail(status, RGN_GROUND_QUERY_BUFFER_TOO_SMALL);
}

bool publicContracts() {
    using namespace rgn;
    bool ok = true;
    int admitted{}, refused{};
    for (auto partition : {GroundRegionPartitioning::watershed,
                           GroundRegionPartitioning::monotone,
                           GroundRegionPartitioning::layers}) {
        for (float scale : {1.F, 4.F}) {
            GroundBuildSettings settings;
            settings.cellSize = settings.cellHeight = settings.agentHeight = scale;
            settings.agentRadius = 0;
            settings.minimumRegionSize = settings.mergedRegionSize = 0;
            settings.maximumEdgeLength = settings.detailSampleDistance = 0;
            settings.maximumGeneratedLinks = settings.maximumInspectionCells = 0;
            settings.maximumStraightPathPoints = 2;
            settings.regionPartitioning = partition;
            const Vec3 a{-17 * scale, 31 * scale, 5 * scale}, b{7 * scale, 31 * scale, 5 * scale};
            const Vec3 c{7 * scale, 47 * scale, 5 * scale}, d{-17 * scale, 47 * scale, 5 * scale};
            const TriangleSoup floor({{a, c, d}, {a, b, c}});
            const Aabb bounds{{a.x, a.y, a.z - 2 * scale}, {c.x, c.y, c.z + 6 * scale}};
            const Vec3 start{a.x + 3 * scale, a.y + 3 * scale, a.z};
            const Vec3 goal{a.x + 21 * scale, a.y + 13 * scale, a.z};
            for (int vertices : {6, 3}) {
                settings.maximumVerticesPerPolygon = vertices;
                GroundNavigationProvider provider;
                if (!require(static_cast<bool>(provider.build(floor, bounds, settings)),
                             "public fixture must build"))
                    return false;
                if (vertices == 6) {
                    const Vec3 shortGoal{start.x + scale * .25F, start.y, start.z};
                    const auto forward = provider.findPath(start, shortGoal);
                    const auto reverse = provider.findPath(shortGoal, start);
                    ok &= require(
                        provider.field().polygonCount == 1 && forward && reverse,
                        "single-polygon route must use its exact two-point straight budget");
                    if (forward && reverse)
                        admitted += 2;
                    const auto longForward = provider.findPath(start, goal);
                    const auto longReverse = provider.findPath(goal, start);
                    ok &= require(longForward.status == PathStatus::budgetExceeded
                                      && longReverse.status == PathStatus::budgetExceeded,
                                  "mandatory surface samples still consume the same output budget");
                    if (longForward.status == PathStatus::budgetExceeded
                        && longReverse.status == PathStatus::budgetExceeded)
                        refused += 2;
                } else {
                    const auto forward = provider.findPath(start, goal);
                    const auto reverse = provider.findPath(goal, start);
                    ok &= require(provider.field().polygonCount == 2
                                      && forward.status == PathStatus::budgetExceeded
                                      && reverse.status == PathStatus::budgetExceeded,
                                  "all-crossing portal points remain required under the same "
                                  "two-point budget");
                    if (forward.status == PathStatus::budgetExceeded
                        && reverse.status == PathStatus::budgetExceeded)
                        refused += 2;
                }
            }
        }
    }
    std::cout << "public straight capacity: " << admitted << " exact routes, " << refused
              << " genuine refusals\n";
    return ok;
}

bool retainsCollinearLinkInStraightPath() {
    const unsigned short vertices[] = {0, 0, 0, 0, 0, 4, 4,  0, 4, 4,  0, 0,
                                       6, 0, 0, 6, 0, 4, 10, 0, 4, 10, 0, 0};
    const unsigned short polygons[] = {
        0, 1, 2, 3, 0xffff, 0xffff, 0xffff, 0xffff, 4, 5, 6, 7, 0xffff, 0xffff, 0xffff, 0xffff};
    const unsigned short flags[] = {1, 1};
    const unsigned char areas[] = {0, 0};
    const float endpoints[] = {3, 0, 2, 7, 0, 2};
    const float radius[] = {0.5F};
    const unsigned char direction[] = {RGN_GROUND_QUERY_OFFMESH_CON_BIDIR};
    rgnGroundQueryNavMeshCreateParams parameters{};
    parameters.verts = vertices;
    parameters.vertCount = 8;
    parameters.polys = polygons;
    parameters.polyFlags = flags;
    parameters.polyAreas = areas;
    parameters.polyCount = 2;
    parameters.nvp = 4;
    parameters.bmax[0] = 10;
    parameters.bmax[1] = 2;
    parameters.bmax[2] = 4;
    parameters.walkableHeight = 2;
    parameters.walkableRadius = 0.5F;
    parameters.walkableClimb = 0.5F;
    parameters.cs = 1;
    parameters.ch = 1;
    parameters.offMeshConVerts = endpoints;
    parameters.offMeshConRad = radius;
    parameters.offMeshConFlags = flags;
    parameters.offMeshConAreas = areas;
    parameters.offMeshConDir = direction;
    parameters.offMeshConCount = 1;
    unsigned char* data = nullptr;
    int size{};
    if (rgnGroundQueryCreateNavMeshData(&parameters, &data, &size)
        != RGN_GROUND_QUERY_NAVMESH_DATA_SUCCESS)
        return false;
    rgnGroundQueryNavMesh mesh;
    if (rgnGroundQueryStatusFailed(mesh.init(data, size, RGN_GROUND_QUERY_TILE_FREE_DATA))) {
        rgnGroundQueryFree(data);
        return false;
    }
    rgnGroundQueryNavMeshQuery query;
    if (rgnGroundQueryStatusFailed(query.init(&mesh, 128)))
        return false;
    const rgnGroundQueryNavMesh& immutableMesh = mesh;
    const auto base = mesh.getPolyRefBase(immutableMesh.getTile(0));
    for (const bool reverse : {false, true}) {
        const rgnGroundQueryPolyRef corridor[] = {
            base + (reverse ? 1 : 0), base + 2, base + (reverse ? 0 : 1)};
        const float start[] = {reverse ? 9.0F : 1.0F, 0, 2};
        const float end[] = {reverse ? 1.0F : 9.0F, 0, 2};
        for (const int options : {0,
                                  static_cast<int>(RGN_GROUND_QUERY_STRAIGHTPATH_AREA_CROSSINGS),
                                  static_cast<int>(RGN_GROUND_QUERY_STRAIGHTPATH_ALL_CROSSINGS)}) {
            for (const int capacity : {2, 4, 8}) {
                float points[24]{};
                unsigned char pointFlags[8]{};
                rgnGroundQueryPolyRef references[8]{};
                int count{};
                const auto status = query.findStraightPath(start,
                                                           end,
                                                           corridor,
                                                           3,
                                                           points,
                                                           pointFlags,
                                                           references,
                                                           &count,
                                                           capacity,
                                                           options);
                if (rgnGroundQueryStatusFailed(status) || count != (capacity < 4 ? 2 : 4)
                    || rgnGroundQueryStatusDetail(status, RGN_GROUND_QUERY_BUFFER_TOO_SMALL)
                           != (capacity < 4)
                    || pointFlags[1] != RGN_GROUND_QUERY_STRAIGHTPATH_OFFMESH_CONNECTION
                    || references[1] != base + 2 || points[3] != (reverse ? 7.0F : 3.0F)
                    || points[4] != 0 || points[5] != 2)
                    return false;
                if (capacity >= 4
                    && (points[6] != (reverse ? 3.0F : 7.0F) || points[7] != 0 || points[8] != 2
                        || references[2] != corridor[2] || pointFlags[2] != 0))
                    return false;
            }
        }
    }
    return true;
}

} // namespace

int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "--partial-memory")
        return partialMemory() ? EXIT_SUCCESS : EXIT_FAILURE;
    if (argc == 2 && std::string_view(argv[1]) == "--near-anchors-only")
        return nearEndpoints() ? EXIT_SUCCESS : EXIT_FAILURE;
    bool ok = nearEndpoints();
    ok &= guardedContracts();
    ok &= publicContracts();
    ok &= retainsCollinearLinkInStraightPath();
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
