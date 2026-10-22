#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/world/geometry/triangle_soup.h>

#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../../tools/scene/obj_mesh.h"
#include "ground_partition_backend_contract.h"
namespace {
using namespace rgn;
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
void word(float value) {
    std::cout << std::hex << std::bit_cast<std::uint32_t>(value) << ',' << std::dec;
}
void point(Vec3 value) {
    word(value.x);
    word(value.y);
    word(value.z);
}
GroundBuildSettings settings(GroundRegionPartitioning mode) {
    GroundBuildSettings value;
    value.regionPartitioning = mode;
    value.cellSize = .3F;
    value.cellHeight = .2F;
    value.agentRadius = .6F;
    value.agentHeight = 2;
    value.maximumClimb = .9F;
    value.maximumJumpRise = 1.25F;
    value.maximumJumpDistance = 4;
    value.maximumFallDistance = 3;
    value.minimumRegionSize = 8;
    value.mergedRegionSize = 20;
    value.maximumGeneratedLinks = 0;
    value.maximumCellCount = 16000000;
    value.maximumPathPolygons = 8192;
    value.maximumStraightPathPoints = 8192;
    return value;
}
void sameGeometry(const GroundDebugSnapshot& before, const GroundDebugSnapshot& after) {
    require(before.polygons.size() == after.polygons.size(),
            "refusal retains published polygon count");
    for (std::size_t i = 0; i < before.polygons.size(); ++i) {
        const auto& a = before.polygons[i];
        const auto& b = after.polygons[i];
        require(a.vertexCount == b.vertexCount, "refusal retains polygon structure");
        for (std::size_t j = 0; j < a.vertexCount; ++j)
            require(a.vertices[j] == b.vertices[j], "refusal retains published polygon geometry");
    }
}
void refusals(GroundNavigationProvider& provider,
              const TriangleSoup& geometry,
              Aabb bounds,
              GroundRegionPartitioning mode,
              unsigned sceneId,
              unsigned phase) {
    const auto before = provider.debugSnapshot();
    auto invalid = settings(mode);
    invalid.regionPartitioning = std::bit_cast<GroundRegionPartitioning>(std::uint32_t{99});
    require(!invalid.valid(), "unknown partition capability explicitly invalid");
    const auto unknown = provider.build(geometry, bounds, invalid);
    require(unknown.status == GroundBuildStatus::invalidInput,
            "unknown mode returns typed refusal");
    sameGeometry(before, provider.debugSnapshot());
    auto exhausted = settings(mode);
    exhausted.maximumCellCount = 1;
    const auto denied = provider.build(geometry, bounds, exhausted);
    require(denied.status == GroundBuildStatus::budgetExceeded,
            "cell grant returns typed exhaustion");
    sameGeometry(before, provider.debugSnapshot());
    std::cout << "refusal," << sceneId << ',' << static_cast<unsigned>(mode) << ',' << phase << ','
              << static_cast<unsigned>(unknown.status) << ','
              << static_cast<unsigned>(denied.status) << '\n';
}
using Queries = std::vector<std::pair<Vec3, Vec3>>;
Queries collectQueries(const GroundDebugSnapshot& snapshot) {
    Queries queries;
    std::vector<Vec3> centers;
    centers.reserve(snapshot.polygons.size());
    for (const auto& polygon : snapshot.polygons) {
        Vec3 center;
        for (std::size_t i = 0; i < polygon.vertexCount; ++i)
            center += polygon.vertices[i];
        centers.push_back(center * (1.F / static_cast<float>(polygon.vertexCount)));
    }
    for (std::size_t i = 0; i < 8; ++i) {
        const auto first = (i * 11) % centers.size();
        auto second = (first + centers.size() / 2 + i + 1) % centers.size();
        if (first == second)
            second = (first + 1) % centers.size();
        queries.emplace_back(centers[first], centers[second]);
    }
    return queries;
}
std::size_t queryBatch(GroundNavigationProvider& provider,
                       const Queries& queries,
                       unsigned sceneId,
                       GroundRegionPartitioning mode,
                       unsigned phase) {
    std::size_t successes{};
    for (std::size_t i = 0; i < queries.size(); ++i)
        for (bool reverse : {false, true}) {
            const auto [a, b] = queries[i];
            QueryOptions options;
            options.search.allowPartial = false;
            const auto result = provider.findPath(reverse ? b : a, reverse ? a : b, options);
            std::cout << "query," << sceneId << ',' << static_cast<unsigned>(mode) << ',' << phase
                      << ',' << i << ',' << reverse << ',' << static_cast<unsigned>(result.status)
                      << ',' << result.path.points.size() << ',';
            word(result.path.cost);
            word(result.path.length);
            for (const auto& item : result.path.points)
                point(item.position);
            std::cout << '\n';
            successes += result.status == PathStatus::success ? 1U : 0U;
        }
    return successes;
}
void partitionedScene(const rgn_scene::Mesh& mesh,
                      GroundRegionPartitioning mode,
                      unsigned sceneId,
                      Vec3 editCenter) {
    auto triangles = mesh.triangles;
    GroundNavigationProvider provider;
    std::vector<std::pair<Vec3, Vec3>> queries;
    for (unsigned phase = 0; phase < 2; ++phase) {
        if (phase) {
            const auto removed = std::erase_if(triangles, [&](const auto& t) {
                const auto center = (t.a + t.b + t.c) * (1.F / 3.F);
                return std::abs(center.x - editCenter.x) < 3
                       && std::abs(center.y - editCenter.y) < 3;
            });
            require(removed && !triangles.empty(), "generic local edit removes geometry");
        }
        const TriangleSoup geometry(triangles);
        const auto built = provider.build(geometry, mesh.bounds, settings(mode));
        if (!built)
            std::cerr << "build status=" << static_cast<unsigned>(built.status)
                      << " message=" << built.message << "\n";
        require(bool(built), "every declared partition builds the external scene");
        const auto snapshot = provider.debugSnapshot();
        require(snapshot.polygons.size() >= 2, "nontrivial partition geometry");
        std::cout << "build," << sceneId << ',' << static_cast<unsigned>(mode) << ',' << phase
                  << ',' << snapshot.polygons.size() << '\n';
        if (!phase)
            queries = collectQueries(snapshot);
        const auto successes = queryBatch(provider, queries, sceneId, mode, phase);
        require(successes > 0, "each initial/edited partition has executable query results");
        refusals(provider, geometry, mesh.bounds, mode, sceneId, phase);
        std::cout << "phase," << sceneId << ',' << static_cast<unsigned>(mode) << ',' << phase
                  << ',' << successes << '\n';
    }
}
void scene(const char* filename, unsigned sceneId) {
    const auto mesh = rgn_scene::readObj(filename);
    require(!mesh.triangles.empty(), "nonempty external geometry");
    const auto selected = mesh.triangles[mesh.triangles.size() / 2];
    const auto editCenter = (selected.a + selected.b + selected.c) * (1.F / 3.F);
    const std::array modes{GroundRegionPartitioning::watershed,
                           GroundRegionPartitioning::monotone,
                           GroundRegionPartitioning::layers};
    for (const auto mode : modes)
        partitionedScene(mesh, mode, sceneId, editCenter);
}

} // namespace
int main(int argc, char** argv) try {
    require(argc == 3, "two external OBJ inputs");
    partition_backend_test::contracts();
    scene(argv[1], 0);
    scene(argv[2], 1);
    std::cout << "summary,3,2,2,192\n";
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
