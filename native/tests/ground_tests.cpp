#include <rgn/navigation/navigation.h>
#include <rgn/navigation/providers/volume_navigation_provider.h>
#include <rgn/planning/core/navigation_corridor.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <initializer_list>
#include <iostream>
#include <memory>
#include <string_view>
#include <utility>
#include <vector>

#include "ground_query.h"
#include "ground_query_allocation.h"
#include "ground_query_mesh.h"
#include "ground_query_mesh_builder.h"
#include "ground_query_status.h"

namespace {
bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

bool detailSamplingVariant(float scale,
                           rgn::GroundRegionPartitioning partitioning,
                           int polygonVertices,
                           unsigned variant) {
    using namespace rgn;
    const bool rotated = (variant & 1U) != 0;
    const bool ramp = (variant & 2U) != 0;
    const auto transform = [=](Vec3 p) {
        p = p * scale;
        return rotated ? Vec3{40 * scale - p.y, p.x - 20 * scale, p.z + 3 * scale} : p;
    };
    const auto point = [&](float x, float y) { return transform({x, y, ramp ? x * .125F : 0}); };
    std::vector<Triangle> faces{{point(0, 0), point(24, 24), point(0, 24)},
                                {point(0, 0), point(24, 0), point(24, 24)}};
    if ((variant & 4U) != 0)
        std::reverse(faces.begin(), faces.end());
    const TriangleSoup floor(std::move(faces));
    const auto a = transform({0, 0, -2}), b = transform({24, 24, 6});
    const Aabb bounds{{std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z)},
                      {std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z)}};
    GroundBuildSettings settings;
    settings.cellSize = .4F * scale;
    settings.cellHeight = .2F * scale;
    settings.agentHeight = 1.6F * scale;
    settings.agentRadius = .25F * scale;
    settings.maximumClimb = .6F * scale;
    settings.maximumJumpRise = 1.25F * scale;
    settings.maximumEdgeLength = 12 * scale;
    settings.maximumGeneratedLinks = 0;
    settings.maximumVerticesPerPolygon = polygonVertices;
    settings.regionPartitioning = partitioning;
    GroundNavigationProvider provider;
    const auto start = point(3, 3), goal = point(21, 21);
    for (const float sampling : {0.0F, .5F, std::nextafter(.9F, 0.0F), .9F, 6.0F}) {
        settings.detailSampleDistance = sampling;
        const auto built = provider.build(floor, bounds, settings);
        if (!require(settings.valid() && built && provider.valid()
                         && provider.field().polygonCount > 0,
                     "every accepted detail-sampling policy must retain a navigable outline")) {
            std::cerr << "scale=" << scale << " partition=" << static_cast<unsigned>(partitioning)
                      << " polygon_vertices=" << polygonVertices << " variant=" << variant
                      << " sampling=" << sampling
                      << " status=" << static_cast<unsigned>(built.status)
                      << " message=" << built.message << '\n';
            return false;
        }
        if (!require(provider.findPath(start, goal) && provider.findPath(goal, start),
                     "disabled sampling must route both ways under every partition and transform"))
            return false;
        if (sampling == 0) {
            auto denied = settings;
            denied.maximumCellCount = 1;
            const auto polygons = provider.field().polygonCount;
            if (!require(provider.build(floor, bounds, denied).status
                                 == GroundBuildStatus::budgetExceeded
                             && provider.field().polygonCount == polygons
                             && provider.findPath(start, goal),
                         "rejected replacement must retain the published zero-sampling mesh"))
                return false;
        }
    }
    return true;
}

bool detailSamplingContract() {
    using namespace rgn;
    for (const float scale : {.5F, 1.0F, 2.0F})
        for (const auto partitioning : {GroundRegionPartitioning::watershed,
                                        GroundRegionPartitioning::monotone,
                                        GroundRegionPartitioning::layers})
            for (const int polygonVertices : {3, 6})
                for (unsigned variant = 0; variant < 8; ++variant)
                    if (!detailSamplingVariant(scale, partitioning, polygonVertices, variant))
                        return false;
    std::cout << "detail_sampling_builds=720 routes=1440 retained_replacements=144\n";
    return true;
}

bool hasSelectedLinkOccurrences(const rgn::Path& path) {
    using namespace rgn;
    if (path.topology.size() != 1 || path.discontinuities.empty()
        || !validPathDiscontinuities(path))
        return false;
    const auto& view = path.topology.front().geometry;
    std::size_t occurrence{};
    for (const auto& cell : view.cells()) {
        if (!cell.transition)
            continue;
        if (occurrence >= path.discontinuities.size())
            return false;
        const auto& link = path.discontinuities[occurrence++];
        if (link.source != view.snapshot->source || link.reference != cell.reference)
            return false;
        const auto entry = path.points[link.entryPathPoint].position;
        const auto exit = path.points[link.exitPathPoint].position;
        const auto a = view.snapshot->vertices[cell.firstVertex];
        const auto b = view.snapshot->vertices[cell.firstVertex + 1];
        if (!((entry == a && exit == b) || (entry == b && exit == a)))
            return false;
    }
    return occurrence == path.discontinuities.size();
}

void* rejectTemporaryAllocation(std::size_t size, rgnGroundQueryAllocHint hint) {
    // NOLINTNEXTLINE(cppcoreguidelines-no-malloc): callback must match the kernel allocator ABI.
    return hint == RGN_GROUND_QUERY_ALLOC_TEMP ? nullptr : std::malloc(size);
}

void releaseTestAllocation(void* memory) {
    // NOLINTNEXTLINE(cppcoreguidelines-no-malloc): callback releases memory from the matching ABI.
    std::free(memory);
}

int queryAllocationBudget = 0;

void* allocateWithinBudget(std::size_t size, rgnGroundQueryAllocHint) {
    if (queryAllocationBudget <= 0)
        return nullptr;
    --queryAllocationBudget;
    // NOLINTNEXTLINE(cppcoreguidelines-no-malloc): callback must match the kernel allocator ABI.
    return std::malloc(size);
}

bool reportsQueryStateAllocationFailure() {
    rgnGroundQueryNavMesh mesh;
    rgnGroundQueryNavMeshQuery query;
    queryAllocationBudget = 1;
    rgnGroundQueryAllocSetCustom(allocateWithinBudget, releaseTestAllocation);
    const rgnGroundQueryStatus status = query.init(&mesh, 128);
    rgnGroundQueryAllocSetCustom(nullptr, nullptr);
    return rgnGroundQueryStatusFailed(status)
           && rgnGroundQueryStatusDetail(status, RGN_GROUND_QUERY_OUT_OF_MEMORY);
}

rgnGroundQueryNavMeshDataStatus createSimpleTileData(unsigned char** data,
                                                     int* dataSize,
                                                     const bool buildBoundingVolumeTree,
                                                     const bool clockwise = false) {
    const unsigned short vertices[] = {0, 0, 0, 4, 0, 0, 0, 0, 4};
    const unsigned short polygons[] = {0,
                                       static_cast<unsigned short>(clockwise ? 2 : 1),
                                       static_cast<unsigned short>(clockwise ? 1 : 2),
                                       0,
                                       0,
                                       0};
    const unsigned short flags[] = {1};
    const unsigned char areas[] = {0};
    rgnGroundQueryNavMeshCreateParams parameters{};
    parameters.verts = vertices;
    parameters.vertCount = 3;
    parameters.polys = polygons;
    parameters.polyFlags = flags;
    parameters.polyAreas = areas;
    parameters.polyCount = 1;
    parameters.nvp = 3;
    parameters.bmin[0] = 0.0F;
    parameters.bmin[1] = 0.0F;
    parameters.bmin[2] = 0.0F;
    parameters.bmax[0] = 4.0F;
    parameters.bmax[1] = 1.0F;
    parameters.bmax[2] = 4.0F;
    parameters.walkableHeight = 2.0F;
    parameters.walkableRadius = 0.5F;
    parameters.walkableClimb = 0.5F;
    parameters.cs = 1.0F;
    parameters.ch = 1.0F;
    parameters.buildBvTree = buildBoundingVolumeTree;
    return rgnGroundQueryCreateNavMeshData(&parameters, data, dataSize);
}

std::uint32_t samplingState = 0;
std::size_t samplingDraws = 0;
float samplingRandom() {
    ++samplingDraws;
    samplingState = samplingState * 1664525U + 1013904223U;
    return static_cast<float>(samplingState >> 8U) / 16777216.0F;
}

bool randomPolygonContract(const char* capturePath = nullptr) {
    unsigned char* data{};
    int size{};
    if (createSimpleTileData(&data, &size, true, true) != RGN_GROUND_QUERY_NAVMESH_DATA_SUCCESS)
        return false;
    rgnGroundQueryNavMesh mesh;
    if (rgnGroundQueryStatusFailed(mesh.init(data, size, RGN_GROUND_QUERY_TILE_FREE_DATA))) {
        rgnGroundQueryFree(data);
        return false;
    }
    rgnGroundQueryNavMeshQuery query;
    if (rgnGroundQueryStatusFailed(query.init(&mesh, 128)))
        return false;
    const rgnGroundQueryNavMesh& immutable = mesh;
    const auto base = mesh.getPolyRefBase(immutable.getTile(0));
    const rgnGroundQueryQueryFilter filter;
    const float center[] = {1, 0, 1};
    std::ofstream capture;
    if (capturePath) {
        capture.open(capturePath, std::ios::binary);
        if (!capture)
            return false;
    }
    for (const bool aroundCircle : {false, true}) {
        samplingState = 0x51a94e3bU;
        samplingDraws = 0;
        double xSum = 0, zSum = 0;
        for (unsigned sample = 0; sample < 10000; ++sample) {
            rgnGroundQueryPolyRef reference{};
            float point[3]{};
            const auto status =
                aroundCircle ? query.findRandomPointAroundCircle(
                                   base, center, 20, &filter, samplingRandom, &reference, point)
                             : query.findRandomPoint(&filter, samplingRandom, &reference, point);
            if (rgnGroundQueryStatusFailed(status) || reference != base || !std::isfinite(point[0])
                || !std::isfinite(point[2]) || point[1] != 0 || point[0] < 0 || point[2] < 0
                || point[0] + point[2] > 4.00001F)
                return false;
            xSum += static_cast<double>(point[0]);
            zSum += static_cast<double>(point[2]);
            if (capture.is_open())
                capture.write(reinterpret_cast<const char*>(point), sizeof(point));
        }
        if (samplingDraws != (aroundCircle ? 30000U : 40000U)
            || std::abs(xSum / 10000 - 4.0 / 3.0) > 0.04
            || std::abs(zSum / 10000 - 4.0 / 3.0) > 0.04)
            return false;
    }
    return !capture.is_open() || static_cast<bool>(capture);
}

bool layeredTileLookupContract() {
    rgnGroundQueryNavMesh mesh;
    std::array<const rgnGroundQueryMeshTile*, 4> tiles{};
    if (mesh.getTilesAt(0, 0, tiles.data(), 4) != 0)
        return false;
    rgnGroundQueryNavMeshParams parameters{};
    parameters.tileWidth = 4;
    parameters.tileHeight = 4;
    parameters.maxTiles = 8;
    parameters.maxPolys = 1;
    if (rgnGroundQueryStatusFailed(mesh.init(&parameters)))
        return false;
    const auto add = [&](int x, int layer) {
        unsigned char* data{};
        int size{};
        if (createSimpleTileData(&data, &size, false) != RGN_GROUND_QUERY_NAVMESH_DATA_SUCCESS)
            return false;
        auto* header = reinterpret_cast<rgnGroundQueryMeshHeader*>(data);
        header->x = x;
        header->layer = layer;
        if (rgnGroundQueryStatusFailed(
                mesh.addTile(data, size, RGN_GROUND_QUERY_TILE_FREE_DATA, 0, nullptr))) {
            rgnGroundQueryFree(data);
            return false;
        }
        return true;
    };
    if (!add(0, 0) || !add(0, 1) || !add(0, 2) || !add(8, 0) || !add(-8, 0))
        return false;
    // Other coordinates collide in the same hash bucket; layers retain insertion order.
    const auto check = [&](std::initializer_list<int> layers) {
        for (int capacity : {-1, 0, 1, 2, 3, 4}) {
            tiles.fill(nullptr);
            const int expected = std::max(0, std::min(capacity, static_cast<int>(layers.size())));
            if (mesh.getTilesAt(0, 0, tiles.data(), capacity) != expected)
                return false;
            for (std::size_t index = 0; index < tiles.size(); ++index) {
                const auto* wanted = index < static_cast<std::size_t>(expected)
                                         ? mesh.getTileAt(0, 0, layers.begin()[index])
                                         : nullptr;
                if (tiles[index] != wanted)
                    return false;
            }
        }
        tiles.fill(nullptr);
        return mesh.getTilesAt(17, 9, tiles.data(), 4) == 0
               && mesh.getTilesAt(0, 0, static_cast<const rgnGroundQueryMeshTile**>(nullptr), 4)
                      == 0;
    };
    if (!check({2, 1, 0})
        || rgnGroundQueryStatusFailed(mesh.removeTile(mesh.getTileRefAt(0, 0, 1), nullptr, nullptr))
        || !check({2, 0}) || !add(0, 1))
        return false;
    return check({1, 2, 0});
}

bool rejectsBoundingVolumeAllocationFailure() {
    unsigned char sentinel = 0;
    unsigned char* data = &sentinel;
    int dataSize = -1;
    rgnGroundQueryAllocSetCustom(rejectTemporaryAllocation, releaseTestAllocation);
    const rgnGroundQueryNavMeshDataStatus status = createSimpleTileData(&data, &dataSize, true);
    rgnGroundQueryAllocSetCustom(nullptr, nullptr);
    if (data && data != &sentinel)
        rgnGroundQueryFree(data);
    return status == RGN_GROUND_QUERY_NAVMESH_DATA_ALLOCATION_FAILURE && data == nullptr
           && dataSize == 0;
}

bool rejectsTruncatedTileData() {
    unsigned char* data = nullptr;
    int dataSize = 0;
    if (createSimpleTileData(&data, &dataSize, false) != RGN_GROUND_QUERY_NAVMESH_DATA_SUCCESS) {
        return false;
    }

    rgnGroundQueryNavMesh mesh;
    const rgnGroundQueryStatus status = mesh.init(data, dataSize - 1, 0);
    rgnGroundQueryFree(data);
    return rgnGroundQueryStatusFailed(status)
           && rgnGroundQueryStatusDetail(status, RGN_GROUND_QUERY_INVALID_PARAM);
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
            for (const int capacity : {2, 8}) {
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
                if (rgnGroundQueryStatusFailed(status) || count != (capacity == 2 ? 2 : 4)
                    || rgnGroundQueryStatusDetail(status, RGN_GROUND_QUERY_BUFFER_TOO_SMALL)
                           != (capacity == 2)
                    || pointFlags[1] != RGN_GROUND_QUERY_STRAIGHTPATH_OFFMESH_CONNECTION
                    || references[1] != base + 2 || points[3] != (reverse ? 7.0F : 3.0F)
                    || points[4] != 0 || points[5] != 2)
                    return false;
                if (capacity == 8
                    && (points[6] != (reverse ? 3.0F : 7.0F) || points[7] != 0 || points[8] != 2
                        || references[2] != corridor[2] || pointFlags[2] != 0))
                    return false;
            }
        }
    }
    return true;
}

void appendHorizontalQuad(std::vector<rgn::Triangle>& triangles,
                          float minimumX,
                          float minimumY,
                          float maximumX,
                          float maximumY,
                          float height,
                          bool walkable = true) {
    using rgn::Triangle;
    const Triangle first{
        {minimumX, minimumY, height},
        walkable ? rgn::Vec3{maximumX, maximumY, height} : rgn::Vec3{minimumX, maximumY, height},
        walkable ? rgn::Vec3{minimumX, maximumY, height} : rgn::Vec3{maximumX, maximumY, height}};
    const Triangle second{
        {minimumX, minimumY, height},
        walkable ? rgn::Vec3{maximumX, minimumY, height} : rgn::Vec3{maximumX, maximumY, height},
        walkable ? rgn::Vec3{maximumX, maximumY, height} : rgn::Vec3{maximumX, minimumY, height}};
    triangles.push_back(first);
    triangles.push_back(second);
}
bool respectsProjectedJumpRange() {
    using namespace rgn;
    GroundNavigationProvider provider;
    for (const float scale : {1.0F, 0.5F, 2.0F}) {
        std::vector<Triangle> geometry;
        appendHorizontalQuad(geometry, -6 * scale, -3 * scale, -scale, 3 * scale, 0);
        appendHorizontalQuad(geometry, scale, -3 * scale, 6 * scale, 3 * scale, 0);
        GroundBuildSettings settings;
        settings.cellSize = .3F * scale;
        settings.cellHeight = .2F * scale;
        settings.agentHeight = 2 * scale;
        settings.agentRadius = .5F * scale;
        settings.maximumClimb = .5F * scale;
        settings.maximumJumpDistance = 4 * scale;
        settings.maximumJumpRise = 2 * scale;
        settings.maximumFallDistance = 4 * scale;
        settings.maximumGeneratedLinks = 256;
        if (!provider.build(
                TriangleSoup(geometry),
                {{-6 * scale, -3 * scale, -2 * scale}, {6 * scale, 3 * scale, 10 * scale}},
                settings))
            return false;
        for (const float offset : {0.0F, 1.5F, -1.5F}) {
            const Vec3 start{-3 * scale, offset * scale, 0};
            const Vec3 goal{3 * scale, 0, 0};
            for (const bool reverse : {false, true}) {
                const auto result =
                    provider.findPath(reverse ? goal : start, reverse ? start : goal);
                if (!result || result.path.discontinuities.empty()
                    || !validPathDiscontinuities(result.path))
                    return false;
                for (const auto& link : result.path.discontinuities) {
                    const auto delta = result.path.points[link.exitPathPoint].position
                                       - result.path.points[link.entryPathPoint].position;
                    if (std::hypot(delta.x, delta.y) > settings.maximumJumpDistance
                        || delta.z > settings.maximumJumpRise
                        || -delta.z > settings.maximumFallDistance)
                        return false;
                }
            }
        }
    }
    return true;
}
} // namespace

int main(int argc, char** argv) {
    if (argc == 3 && std::string_view(argv[1]) == "--random-capture")
        return randomPolygonContract(argv[2]) ? EXIT_SUCCESS : EXIT_FAILURE;
    using namespace rgn;
    if (!require(
            respectsProjectedJumpRange(),
            "projected jumps must stay within physical limits in both directions after rebuild"))
        return EXIT_FAILURE;
    bool ok =
        require(detailSamplingContract(), "detail sampling must preserve its public zero policy");
    ok &= require(randomPolygonContract(),
                  "random polygon samples preserve bounds, centroid and RNG consumption");
    ok &= require(layeredTileLookupContract(),
                  "tile lookup must preserve layered order, capacity guards and hash filtering");
    ok &= require(rejectsBoundingVolumeAllocationFailure(),
                  "Ground tile serialization must report a rejected BV-tree allocation");
    ok &= require(reportsQueryStateAllocationFailure(),
                  "Ground query initialization must report rejected internal allocations");
    ok &= require(rejectsTruncatedTileData(),
                  "Ground tile loading must reject truncated serialized data");
    ok &= require(retainsCollinearLinkInStraightPath(),
                  "collinear links must retain both endpoints in every crossing mode and capacity");
    TriangleSoup floor({
        {{-4.0F, -4.0F, 0.0F}, {4.0F, 4.0F, 0.0F}, {-4.0F, 4.0F, 0.0F}},
        {{-4.0F, -4.0F, 0.0F}, {4.0F, -4.0F, 0.0F}, {4.0F, 4.0F, 0.0F}},
    });
    const Aabb bounds{{-4.0F, -4.0F, -1.0F}, {4.0F, 4.0F, 2.0F}};
    auto provider = std::make_shared<GroundNavigationProvider>();
    const auto result = provider->build(floor, bounds);
    ok &= require(result && provider->valid() && provider->domain() == navigation_domains::ground,
                  "ground provider must build a queryable ground navmesh");
    ok &= require(result.field.triangleCount == 2 && result.field.width > 0
                      && result.field.depth > 0 && result.field.walkableTriangleCount == 2
                      && result.field.spanCount > 0 && result.field.polygonCount > 0,
                  "ground build statistics must describe the complete navmesh pipeline");
    INavigationProvider& generic = *provider;
    const auto path = generic.findPath({-3.0F, -3.0F, 0.0F}, {3.0F, 3.0F, 0.0F});
    if (!path || path.path.points.size() < 2) {
        std::cerr << "ground path status=" << static_cast<int>(path.status)
                  << " message=" << path.message << " points=" << path.path.points.size() << '\n';
    }
    ok &= require(
        path.status == PathStatus::success && path.path.points.size() >= 2
            && distance(path.path.points.front().position, {-3.0F, -3.0F, 0.0F}) < 1.0F
            && distance(path.path.points.back().position, {3.0F, 3.0F, 0.0F}) < 1.0F
            && path.path.corridor.size() == path.path.points.size() && path.path.length > 0.0F
            && path.path.minimumClearance > 0.0F
            && path.path.points.front().direction.lengthSquared() > 0.5F
            && path.path.points.front().recommendedSpeed > 0.0F,
        "ground and volumetric providers must return the same portable PathResult contract");
    const PathEstimate estimate = generic.estimatePath({-3.0F, -3.0F, 0.0F}, {3.0F, 3.0F, 0.0F});
    ok &= require(
        estimate && !estimate.materializedPath
            && std::abs(estimate.cost - path.path.cost) < 1.0e-5F,
        "ground candidate estimation must preserve exact cost without materializing metadata");
    for (const Vec3 requested : {Vec3{-3, -3, 0.7F}, Vec3{3, 3, 0}, Vec3{0, 0, 0.3F}}) {
        const auto projected = generic.estimatePath(requested, requested);
        const auto materialized = generic.findPath(requested, requested);
        ok &= require(projected.status == materialized.status && projected && materialized
                          && !projected.materializedPath && projected.cost == 0
                          && distance(projected.endpoint, materialized.path.points.back().position)
                                 < 1.0e-5F,
                      "point estimates must match materialized surface projection without travel");
    }
    for (const NavigationPathCorridorSample& sample : path.path.corridor)
        ok &= require(sample.availableRadius >= 0.0F,
                      "ground corridor samples must expose non-negative usable clearance");
    const GroundDebugSnapshot successfulDebug = provider->debugSnapshot();
    ok &= require(successfulDebug.queryState == GroundDebugQueryState::success
                      && !successfulDebug.tiles.empty() && !successfulDebug.polygons.empty()
                      && successfulDebug.corridorPolygonCount > 0
                      && std::ranges::any_of(successfulDebug.polygons,
                                             [](const GroundDebugPolygon& polygon) {
                                                 return polygon.start && polygon.corridor;
                                             })
                      && std::ranges::any_of(successfulDebug.polygons,
                                             [](const GroundDebugPolygon& polygon) {
                                                 return polygon.goal && polygon.corridor;
                                             }),
                  "ground debug snapshots must expose baked polygons and the successful corridor");
    const auto projected = provider->findPath({-4.2F, -3.0F, 0.0F}, {4.2F, 3.0F, 0.0F});
    ok &= require(static_cast<bool>(projected),
                  "ground queries must project endpoints across raster erosion and block edges");

    ok &= require(path.path.topology.size() == 1 && path.path.topology.front().geometry.snapshot
                      && path.path.topology.front().geometry.snapshot->valid()
                      && path.path.topology.front().firstPathPoint == 0
                      && path.path.topology.front().lastPathPoint + 1 == path.path.points.size()
                      && path.path.topology.front().geometry.snapshot->cells.size()
                             == successfulDebug.corridorPolygonCount,
                  "each Ground query must retain its own selected cells and detail triangles");
    if (!path.path.topology.empty()) {
        const auto retained = path.path.topology.front().geometry.snapshot;
        const auto before = retained->vertices;
        ok &=
            require(static_cast<bool>(provider->build(floor, bounds)), "snapshot rebuild fixture");
        const auto rebuilt = provider->findPath({-3, -3, 0}, {3, 3, 0});
        ok &= require(
            rebuilt && !rebuilt.path.topology.empty()
                && rebuilt.path.topology.front().geometry.snapshot->source != retained->source
                && retained->vertices == before && retained->valid(),
            "rebuilds must not overwrite retained corridor geometry or reuse its identity");
    }

    TriangleSoup singleBlock({
        {{-0.5F, -0.5F, 0.0F}, {0.5F, 0.5F, 0.0F}, {-0.5F, 0.5F, 0.0F}},
        {{-0.5F, -0.5F, 0.0F}, {0.5F, -0.5F, 0.0F}, {0.5F, 0.5F, 0.0F}},
    });
    GroundBuildSettings singleBlockSettings;
    singleBlockSettings.cellSize = 0.1F;
    singleBlockSettings.cellHeight = 0.1F;
    singleBlockSettings.agentHeight = 1.8F;
    singleBlockSettings.agentRadius = 0.3F;
    singleBlockSettings.maximumClimb = 0.6F;
    singleBlockSettings.maximumJumpRise = 1.25F;
    singleBlockSettings.maximumFallDistance = 3.0F;
    singleBlockSettings.minimumRegionSize = 1;
    singleBlockSettings.mergedRegionSize = 4;
    GroundNavigationProvider singleBlockProvider;
    const auto singleBlockBuild = singleBlockProvider.build(
        singleBlock, {{-0.5F, -0.5F, -0.5F}, {0.5F, 0.5F, 2.0F}}, singleBlockSettings);
    const auto singleBlockPath =
        singleBlockProvider.findPath({-0.05F, 0.0F, 0.0F}, {0.05F, 0.0F, 0.0F});
    if (!singleBlockBuild || !singleBlockPath) {
        std::cerr << "single block build=" << static_cast<int>(singleBlockBuild.status)
                  << " message=" << singleBlockBuild.message
                  << " spans=" << singleBlockBuild.field.spanCount
                  << " polygons=" << singleBlockBuild.field.polygonCount
                  << " path=" << static_cast<int>(singleBlockPath.status)
                  << " path-message=" << singleBlockPath.message << '\n';
    }
    ok &= require(singleBlockBuild && singleBlockBuild.field.polygonCount > 0 && singleBlockPath,
                  "Minecraft-sized agents must retain a navigable core on one-block platforms");

    const auto outside = provider->findPath({-100.0F, -100.0F, 0.0F}, {3.0F, 3.0F, 0.0F});
    ok &= require(outside.status == PathStatus::noPath
                      && outside.message == "start is outside the ground navmesh projection range",
                  "ground projection failures must identify the rejected endpoint");
    const GroundDebugSnapshot rejectedDebug = provider->debugSnapshot();
    ok &= require(rejectedDebug.queryState == GroundDebugQueryState::startProjectionFailed
                      && !rejectedDebug.hasProjectedStart && !rejectedDebug.polygons.empty(),
                  "ground debug snapshots must survive rejected endpoint projection");

    TriangleSoup steppedFloor({
        {{-4.0F, -4.0F, 0.0F}, {0.0F, 4.0F, 0.0F}, {-4.0F, 4.0F, 0.0F}},
        {{-4.0F, -4.0F, 0.0F}, {0.0F, -4.0F, 0.0F}, {0.0F, 4.0F, 0.0F}},
        {{0.0F, -4.0F, 1.0F}, {4.0F, 4.0F, 1.0F}, {0.0F, 4.0F, 1.0F}},
        {{0.0F, -4.0F, 1.0F}, {4.0F, -4.0F, 1.0F}, {4.0F, 4.0F, 1.0F}},
        {{0.0F, -4.0F, 0.0F}, {0.0F, 4.0F, 1.0F}, {0.0F, 4.0F, 0.0F}},
        {{0.0F, -4.0F, 0.0F}, {0.0F, -4.0F, 1.0F}, {0.0F, 4.0F, 1.0F}},
    });
    GroundBuildSettings steppedSettings;
    steppedSettings.cellSize = 0.25F;
    steppedSettings.cellHeight = 0.1F;
    steppedSettings.agentRadius = 0.2F;
    steppedSettings.maximumClimb = 0.6F;
    steppedSettings.maximumJumpRise = 1.25F;
    steppedSettings.maximumJumpDistance = 1.5F;
    steppedSettings.minimumRegionSize = 1;
    steppedSettings.mergedRegionSize = 2;
    GroundNavigationProvider disconnectedStepProvider;
    const auto disconnectedStepBuild = disconnectedStepProvider.build(
        steppedFloor, {{-4.0F, -4.0F, -1.0F}, {4.0F, 4.0F, 3.0F}}, steppedSettings);
    const auto disconnectedStepPath =
        disconnectedStepProvider.findPath({-3.0F, 0.0F, 0.0F}, {3.0F, 0.0F, 1.0F});
    if (disconnectedStepPath.status != PathStatus::noPath) {
        std::cerr << "unlinked step status=" << static_cast<int>(disconnectedStepPath.status)
                  << " points=" << disconnectedStepPath.path.points.size() << '\n';
        for (const PathPoint& point : disconnectedStepPath.path.points)
            std::cerr << "  " << point.position.x << ',' << point.position.y << ','
                      << point.position.z << '\n';
    }
    ok &= require(disconnectedStepBuild && disconnectedStepPath.status == PathStatus::noPath,
                  "a jump-height ledge must not be misrepresented as walkable ground");
    QueryOptions partialOptions;
    partialOptions.search.allowPartial = true;
    const auto disconnectedPartialPath =
        disconnectedStepProvider.findPath({-3.0F, 0.0F, 0.0F}, {3.0F, 0.0F, 1.0F}, partialOptions);
    ok &= require(disconnectedPartialPath.status == PathStatus::partial
                      && !disconnectedPartialPath.path.empty()
                      && disconnectedPartialPath.path.points.back().position.x < 0.0F,
                  "Ground must expose a reachable prefix only when partial results are requested");

    steppedSettings.maximumGeneratedLinks = 64;
    GroundNavigationProvider steppedProvider;
    const auto steppedBuild = steppedProvider.build(
        steppedFloor, {{-4.0F, -4.0F, -1.0F}, {4.0F, 4.0F, 3.0F}}, steppedSettings);
    const auto steppedPath = steppedProvider.findPath({-3.0F, 0.0F, 0.0F}, {3.0F, 0.0F, 1.0F});
    bool preservesDiscreteJump = steppedBuild && steppedPath
                                 && steppedBuild.field.generatedLinkCount > 0
                                 && steppedPath.path.points.size() > 2;
    if (preservesDiscreteJump) {
        preservesDiscreteJump = false;
        for (std::size_t index = 1; index < steppedPath.path.points.size(); ++index) {
            const float rise = steppedPath.path.points[index].position.z
                               - steppedPath.path.points[index - 1].position.z;
            if (rise > steppedSettings.maximumClimb
                && rise <= steppedSettings.maximumJumpRise + steppedSettings.cellHeight) {
                preservesDiscreteJump = true;
                break;
            }
        }
    }
    if (!preservesDiscreteJump) {
        std::cerr << "stepped ground status=" << static_cast<int>(steppedPath.status)
                  << " points=" << steppedPath.path.points.size() << '\n';
        for (const PathPoint& point : steppedPath.path.points)
            std::cerr << "  " << point.position.x << ',' << point.position.y << ','
                      << point.position.z << '\n';
    }
    ok &= require(preservesDiscreteJump,
                  "generated jump links must preserve one executable vertical discontinuity");
    ok &= require(hasSelectedLinkOccurrences(steppedPath.path),
                  "step jumps must retain selected-cell identity and exact ordered endpoints");

    std::vector<Triangle> canopiedStepGeometry{steppedFloor.triangles().begin(),
                                               steppedFloor.triangles().end()};
    appendHorizontalQuad(canopiedStepGeometry, -4.0F, -4.0F, 4.0F, 4.0F, 3.1F, false);
    GroundNavigationProvider canopiedStepProvider;
    const auto canopiedStepBuild =
        canopiedStepProvider.build(TriangleSoup(canopiedStepGeometry),
                                   {{-4.0F, -4.0F, -1.0F}, {4.0F, 4.0F, 4.0F}},
                                   steppedSettings);
    const auto canopiedStepPath =
        canopiedStepProvider.findPath({-3.0F, 0.0F, 0.0F}, {3.0F, 0.0F, 1.0F});
    if (!canopiedStepBuild || !canopiedStepPath) {
        const GroundDebugSnapshot canopyDebug = canopiedStepProvider.debugSnapshot();
        std::cerr << "canopied step build=" << static_cast<int>(canopiedStepBuild.status)
                  << " links=" << canopiedStepBuild.field.generatedLinkCount
                  << " path=" << static_cast<int>(canopiedStepPath.status)
                  << " message=" << canopiedStepPath.message
                  << " debug-links=" << canopyDebug.links.size() << '\n';
    }
    ok &= require(canopiedStepBuild && canopiedStepPath,
                  "step jumps must use a low valid arc under a standable canopy");
    const GroundDebugSnapshot steppedDebug = steppedProvider.debugSnapshot();
    const std::size_t attachedStepLinks = static_cast<std::size_t>(
        std::ranges::count_if(steppedDebug.links, [](const GroundDebugLink& link) {
            return link.startAttached && link.endAttached;
        }));
    ok &= require(!steppedDebug.links.empty()
                      && std::ranges::any_of(steppedDebug.links,
                                             [](const GroundDebugLink& link) {
                                                 return link.corridor && link.startAttached
                                                        && link.endAttached;
                                             }),
                  "ground debug snapshots must identify fully attached off-mesh corridor links");
    ok &= require(attachedStepLinks == steppedBuild.field.generatedLinkCount
                      && steppedBuild.field.generatedLinkCount
                             <= steppedSettings.maximumGeneratedLinks,
                  "only fully attachable traversal links may consume the generated-link budget");

    GroundBuildSettings fallSettings = steppedSettings;
    fallSettings.maximumJumpRise = fallSettings.maximumClimb;
    fallSettings.maximumFallDistance = 1.25F;
    GroundNavigationProvider fallProvider;
    const auto fallBuild =
        fallProvider.build(steppedFloor, {{-4.0F, -4.0F, -1.0F}, {4.0F, 4.0F, 3.0F}}, fallSettings);
    const auto descendingPath = fallProvider.findPath({3.0F, 0.0F, 1.0F}, {-3.0F, 0.0F, 0.0F});
    bool preservesDiscreteFall = fallBuild && descendingPath;
    if (preservesDiscreteFall) {
        preservesDiscreteFall = false;
        for (std::size_t index = 1; index < descendingPath.path.points.size(); ++index) {
            const float drop = descendingPath.path.points[index - 1].position.z
                               - descendingPath.path.points[index].position.z;
            if (drop > fallSettings.maximumClimb
                && drop <= fallSettings.maximumFallDistance + fallSettings.cellHeight) {
                preservesDiscreteFall = true;
                break;
            }
        }
    }
    ok &= require(preservesDiscreteFall,
                  "generated fall links must preserve a survivable downward discontinuity");
    const auto impossibleAscent = fallProvider.findPath({-3.0F, 0.0F, 0.0F}, {3.0F, 0.0F, 1.0F});
    ok &= require(impossibleAscent.status == PathStatus::noPath,
                  "fall links must not permit the inverse upward traversal");
    const GroundDebugSnapshot fallDebug = fallProvider.debugSnapshot();
    const std::size_t attachedFallLinks = static_cast<std::size_t>(
        std::ranges::count_if(fallDebug.links, [](const GroundDebugLink& link) {
            return link.startAttached && link.endAttached;
        }));
    ok &= require(
        !fallDebug.links.empty()
            && std::ranges::all_of(fallDebug.links,
                                   [](const GroundDebugLink& link) { return !link.bidirectional; }),
        "generated jump and fall links must expose their direction to diagnostics");
    ok &= require(std::ranges::any_of(fallDebug.links,
                                      [](const GroundDebugLink& link) {
                                          return link.startAttached && link.endAttached;
                                      }),
                  "fall diagnostics must distinguish fully attached links from stored candidates");
    ok &= require(attachedFallLinks == fallBuild.field.generatedLinkCount,
                  "fall-link accounting must exclude candidates rejected by the baked navmesh");

    TriangleSoup terracedFloor({
        {{-6.0F, -2.0F, 0.0F}, {-2.0F, 2.0F, 0.0F}, {-6.0F, 2.0F, 0.0F}},
        {{-6.0F, -2.0F, 0.0F}, {-2.0F, -2.0F, 0.0F}, {-2.0F, 2.0F, 0.0F}},
        {{-2.0F, -2.0F, 1.0F}, {2.0F, 2.0F, 1.0F}, {-2.0F, 2.0F, 1.0F}},
        {{-2.0F, -2.0F, 1.0F}, {2.0F, -2.0F, 1.0F}, {2.0F, 2.0F, 1.0F}},
        {{2.0F, -2.0F, 2.0F}, {6.0F, 2.0F, 2.0F}, {2.0F, 2.0F, 2.0F}},
        {{2.0F, -2.0F, 2.0F}, {6.0F, -2.0F, 2.0F}, {6.0F, 2.0F, 2.0F}},
        {{-2.0F, -2.0F, 0.0F}, {-2.0F, 2.0F, 1.0F}, {-2.0F, 2.0F, 0.0F}},
        {{-2.0F, -2.0F, 0.0F}, {-2.0F, -2.0F, 1.0F}, {-2.0F, 2.0F, 1.0F}},
        {{2.0F, -2.0F, 1.0F}, {2.0F, 2.0F, 2.0F}, {2.0F, 2.0F, 1.0F}},
        {{2.0F, -2.0F, 1.0F}, {2.0F, -2.0F, 2.0F}, {2.0F, 2.0F, 2.0F}},
    });
    GroundNavigationProvider terracedProvider;
    const auto terracedBuild = terracedProvider.build(
        terracedFloor, {{-6.0F, -2.0F, -1.0F}, {6.0F, 2.0F, 4.0F}}, steppedSettings);
    const auto terracedPath = terracedProvider.findPath({-5.0F, 0.0F, 0.0F}, {5.0F, 0.0F, 2.0F});
    std::size_t executableTransitions{};
    bool boundedTransitions = terracedBuild && terracedPath;
    if (terracedPath) {
        for (std::size_t index = 1; index < terracedPath.path.points.size(); ++index) {
            const float rise = std::abs(terracedPath.path.points[index].position.z
                                        - terracedPath.path.points[index - 1].position.z);
            boundedTransitions &=
                rise <= steppedSettings.maximumJumpRise + steppedSettings.cellHeight;
            if (rise > steppedSettings.maximumClimb)
                ++executableTransitions;
        }
    }
    if (!boundedTransitions || executableTransitions < 2) {
        std::cerr << "terraced ground status=" << static_cast<int>(terracedPath.status)
                  << " points=" << terracedPath.path.points.size()
                  << " transitions=" << executableTransitions << '\n';
        for (const PathPoint& point : terracedPath.path.points)
            std::cerr << "  " << point.position.x << ',' << point.position.y << ','
                      << point.position.z << '\n';
    }
    ok &= require(boundedTransitions && executableTransitions >= 2,
                  "successive off-mesh links must expose their actual executable endpoints");
    ok &= require(terracedBuild.field.generatedLinkCount < steppedSettings.maximumGeneratedLinks,
                  "automatic traversal clustering must avoid exhausting the link budget");

    GroundBuildSettings extractionDiagnosticSettings = steppedSettings;
    extractionDiagnosticSettings.maximumStraightPathPoints = 2;
    GroundNavigationProvider extractionDiagnosticProvider;
    const auto extractionDiagnosticBuild = extractionDiagnosticProvider.build(
        terracedFloor, {{-6.0F, -2.0F, -1.0F}, {6.0F, 2.0F, 4.0F}}, extractionDiagnosticSettings);
    const auto extractionDiagnosticPath =
        extractionDiagnosticProvider.findPath({-5.0F, 0.0F, 0.0F}, {5.0F, 0.0F, 2.0F});
    const GroundDebugSnapshot extractionDiagnostic = extractionDiagnosticProvider.debugSnapshot();
    ok &= require(
        extractionDiagnosticBuild && extractionDiagnosticPath.status == PathStatus::budgetExceeded
            && extractionDiagnostic.queryState == GroundDebugQueryState::pathExtractionFailed
            && extractionDiagnostic.extractionFailure
                   == GroundPathExtractionFailure::straightPathPointBudget,
        "ground diagnostics must identify the exact path-extraction operation that failed");

    GroundBuildSettings traversalSettings = steppedSettings;
    traversalSettings.maximumJumpDistance = 2.0F;
    traversalSettings.maximumFallDistance = 1.25F;
    traversalSettings.maximumGeneratedLinks = 256;

    std::vector<Triangle> diagonalGeometry;
    appendHorizontalQuad(diagonalGeometry, -3.0F, -3.0F, -0.25F, -0.25F, 0.0F);
    appendHorizontalQuad(diagonalGeometry, 0.25F, 0.25F, 3.0F, 3.0F, 1.0F);
    GroundNavigationProvider diagonalProvider;
    const auto diagonalBuild = diagonalProvider.build(TriangleSoup(diagonalGeometry),
                                                      {{-3.0F, -3.0F, -1.0F}, {3.0F, 3.0F, 3.0F}},
                                                      traversalSettings);
    const auto diagonalPath = diagonalProvider.findPath({-1.5F, -1.5F, 0.0F}, {1.5F, 1.5F, 1.0F});
    const auto diagonalDescentPath =
        diagonalProvider.findPath({1.5F, 1.5F, 1.0F}, {-1.5F, -1.5F, 0.0F});
    bool containsDiagonalJump = diagonalBuild && diagonalPath;
    if (containsDiagonalJump) {
        containsDiagonalJump = false;
        for (std::size_t index = 1; index < diagonalPath.path.points.size(); ++index) {
            const Vec3 delta = diagonalPath.path.points[index].position
                               - diagonalPath.path.points[index - 1].position;
            if (delta.z > traversalSettings.maximumClimb && std::abs(delta.x) > 0.1F
                && std::abs(delta.y) > 0.1F) {
                containsDiagonalJump = true;
                break;
            }
        }
    }
    if (!containsDiagonalJump || !diagonalDescentPath)
        std::cerr << "diagonal build=" << static_cast<int>(diagonalBuild.status)
                  << " links=" << diagonalBuild.field.generatedLinkCount
                  << " path=" << static_cast<int>(diagonalPath.status)
                  << " message=" << diagonalPath.message
                  << " descent_path=" << static_cast<int>(diagonalDescentPath.status)
                  << " descent_message=" << diagonalDescentPath.message << '\n';
    ok &= require(containsDiagonalJump && diagonalDescentPath,
                  "automatic traversal links must connect diagonally separated platforms in both "
                  "directions");

    std::vector<Triangle> gapGeometry;
    appendHorizontalQuad(gapGeometry, -3.0F, -1.5F, -0.5F, 1.5F, 0.0F);
    appendHorizontalQuad(gapGeometry, 0.5F, -1.5F, 3.0F, 1.5F, 0.0F);
    GroundNavigationProvider gapProvider;
    const auto gapBuild = gapProvider.build(
        TriangleSoup(gapGeometry), {{-3.0F, -1.5F, -1.0F}, {3.0F, 1.5F, 3.0F}}, traversalSettings);
    const auto gapPath = gapProvider.findPath({-2.0F, 0.0F, 0.0F}, {2.0F, 0.0F, 0.0F});
    if (!gapPath)
        std::cerr << "gap build=" << static_cast<int>(gapBuild.status)
                  << " links=" << gapBuild.field.generatedLinkCount
                  << " path=" << static_cast<int>(gapPath.status) << " message=" << gapPath.message
                  << '\n';
    ok &= require(gapBuild && gapPath && gapBuild.field.generatedLinkCount > 0,
                  "automatic traversal links must bridge reachable horizontal gaps");
    ok &= require(hasSelectedLinkOccurrences(gapPath.path)
                      && hasSelectedLinkOccurrences(descendingPath.path)
                      && hasSelectedLinkOccurrences(diagonalDescentPath.path),
                  "gap, fall and diagonal links must survive as explicit selected occurrences");
    ok &= require(!gapPath.path.topology.empty()
                      && std::ranges::any_of(gapPath.path.topology.front().geometry.snapshot->cells,
                                             [](const NavigationCorridorCell& cell) {
                                                 return cell.transition && cell.triangleCount == 0;
                                             }),
                  "jump links must remain explicit cells, never fabricated surface triangles");

    std::shared_ptr<const NavigationCorridorSnapshot> orphaned;
    {
        GroundNavigationProvider temporary;
        if (temporary.build(floor, bounds)) {
            const auto temporaryPath = temporary.findPath({-3, -3, 0}, {3, 3, 0});
            if (temporaryPath && !temporaryPath.path.topology.empty())
                orphaned = temporaryPath.path.topology.front().geometry.snapshot;
        }
    }
    ok &= require(orphaned && orphaned->valid(),
                  "corridor geometry must outlive both the provider and its query result");

    std::vector<Triangle> obstructedGeometry = gapGeometry;
    appendHorizontalQuad(obstructedGeometry, -1.0F, -1.5F, 1.0F, 1.5F, 1.0F, false);
    GroundNavigationProvider obstructedProvider;
    const auto obstructedBuild =
        obstructedProvider.build(TriangleSoup(obstructedGeometry),
                                 {{-3.0F, -1.5F, -1.0F}, {3.0F, 1.5F, 3.0F}},
                                 traversalSettings);
    const auto obstructedPath =
        obstructedProvider.findPath({-2.0F, 0.0F, 0.0F}, {2.0F, 0.0F, 0.0F});
    ok &= require(obstructedBuild && obstructedPath.status == PathStatus::noPath,
                  "trajectory validation must reject jumps blocked by low overhead geometry");

    const auto svo =
        Volume::empty({{4.0F, -4.0F, -4.0F}, {12.0F, 4.0F, 4.0F}}, {1.0F, 0.0F, 1'024});
    ok &= require(static_cast<bool>(svo), "generic volume provider fixture must build");
    if (svo) {
        auto svoProvider = std::make_shared<VolumeNavigationProvider>(svo.volume);
        const auto volumePath = svoProvider->findPath({4.5F, 0.5F, 0.5F}, {11.5F, 0.5F, 0.5F});
        ok &= require(svoProvider->domain() == navigation_domains::volume && volumePath,
                      "the provider abstraction must preserve volumetric Navigation queries");

        MultiDomainPlanner planner;
        const auto groundProvider = planner.registerProvider(provider);
        const auto volumeProvider = planner.registerProvider(svoProvider);
        NavDomainTransition transition;
        if (groundProvider && volumeProvider) {
            transition.fromProvider = *groundProvider;
            transition.toProvider = *volumeProvider;
        }
        transition.entry = {3.0F, 0.0F, 0.0F};
        transition.exit = {4.5F, 0.5F, 0.5F};
        transition.action = NavAction::fromName("test.climb");
        transition.traversalCost = 1.0F;
        const auto transitionId = planner.addTransition(transition);
        const auto multiDomain = planner.findPath({-3.0F, 0.0F, 0.0F}, {11.5F, 0.5F, 0.5F});
        ok &= require(groundProvider && volumeProvider && transitionId && multiDomain
                          && multiDomain.segments.size() == 2
                          && multiDomain.segments.front().domain == navigation_domains::ground
                          && multiDomain.segments.back().domain == navigation_domains::volume
                          && multiDomain.transitions.front().action
                                 == NavAction::fromName("test.climb"),
                      "one planner must compose real ground and volumetric provider paths");
    }

    GroundBuildSettings limited;
    limited.maximumCellCount = 1;
    const auto rejected = GroundNavigation{}.rasterize(floor, bounds, limited);
    ok &= require(rejected.status == GroundBuildStatus::budgetExceeded,
                  "ground builds must enforce their explicit cell budget");
    GroundBuildSettings invalidCandidateBudget;
    invalidCandidateBudget.candidateLinkOversampling = 0;
    ok &= require(!invalidCandidateBudget.valid(),
                  "ground builds must reject an empty traversal-candidate expansion ratio");
    QueryOptions unsupported;
    unsupported.traversal.agentRadius = 2.0F;
    ok &= require(provider->findPath({}, {}, unsupported).status == PathStatus::invalidRequest,
                  "ground queries larger than the baked agent radius must be rejected");
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
