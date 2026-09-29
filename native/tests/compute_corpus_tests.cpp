#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/navigation/providers/volume_navigation_provider.h>
#include <beyond_the_stars/planning/incremental/navigation_provider_graph.h>
#include <beyond_the_stars/planning/incremental/navigation_provider_routes.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <algorithm>
#include <bit>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <ratio>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "../../tools/scene/obj_mesh.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/planning/core/i_navigation_provider.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/planning/core/query_options.h"
#include "beyond_the_stars/planning/incremental/navigation_compute_backend.h"
#include "beyond_the_stars/planning/incremental/navigation_incremental_routes.h"
#include "beyond_the_stars/world/volume/volume_build_settings.h"
#include "ground_path_support.h"

using namespace beyond_the_stars;
namespace {
using Clock = std::chrono::steady_clock;
void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
struct World {
    std::shared_ptr<const INavigationProvider> provider;
    QueryOptions query;
    std::vector<Vec3> sources;
};
World world(const bts_scene::Mesh& mesh, bool ground) {
    World result;
    result.query.search.algorithm = SearchAlgorithm::aStar;
    result.query.search.allowPartial = false;
    result.query.hierarchy.enabled = false;
    result.query.postProcessing.shortcutPath = ground;
    result.query.postProcessing.smoothingSubdivisions = 0;
    if (ground) {
        result.query.search.heuristic = Heuristic::euclidean;
        auto provider = std::make_shared<GroundNavigationProvider>();
        GroundBuildSettings bake;
        bake.cellSize = .3F;
        bake.cellHeight = .2F;
        bake.agentRadius = .6F;
        bake.maximumClimb = .9F;
        bake.maximumJumpRise = 1.25F;
        bake.minimumRegionSize = 1;
        bake.mergedRegionSize = 4;
        bake.maximumGeneratedLinks = 0;
        const auto built = provider->build(TriangleSoup(mesh.triangles), mesh.bounds, bake);
        if (!built)
            throw std::runtime_error("external Ground load fixture: " + built.message);
        result.query.traversal.agentRadius = .3F;
        for (const auto& polygon : provider->debugSnapshot().polygons) {
            Vec3 center{};
            for (std::size_t i = 0; i < polygon.vertexCount; ++i)
                center = center + polygon.vertices[i];
            result.sources.push_back(center / static_cast<float>(polygon.vertexCount));
        }
        result.provider = std::move(provider);
    } else {
        const auto extent = mesh.bounds.max - mesh.bounds.min;
        const float voxel = std::max({extent.x, extent.y, extent.z}) / 20.F;
        const Vec3 margin{voxel * 2, voxel * 2, voxel * 2};
        const auto built = Volume::build({mesh.bounds.min - margin, mesh.bounds.max + margin},
                                         TriangleSoup(mesh.triangles),
                                         VolumeBuildSettings{voxel});
        require(static_cast<bool>(built), "external flight load fixture");
        result.query.traversal.agentRadius = voxel * .15F;
        result.query.search.connectivity = 26;
        const auto dimensions = built.volume->dimensions();
        for (int z = 0; z < dimensions.z; ++z)
            for (int y = 0; y < dimensions.y; ++y)
                for (int x = 0; x < dimensions.x; ++x)
                    if (!built.volume->occupied({x, y, z}))
                        result.sources.push_back(built.volume->voxelCenter({x, y, z}));
        result.provider = std::make_shared<VolumeNavigationProvider>(built.volume);
    }
    require(result.sources.size() > 8, "load fixture needs many source positions");
    const auto exhausted = std::make_shared<RetainedMemoryBudget>(1);
    auto constrained = result.query;
    constrained.execution.memoryBudget = exhausted;
    const auto refused = result.provider->captureRoutingGraph(
        constrained, NavigationIncrementalSettings{}.memory(exhausted));
    require(refused.status == PathStatus::budgetExceeded && !refused.graph
                && exhausted->used() == 0,
            "public provider graph capture refuses memory without throwing or retaining a graph");
    return result;
}
void certify(const World& fixture, const PathResult& result, bool ground) {
    if (!result)
        return;
    if (ground) {
        require(ground_test::unsupportedPathPoints(result.path) == 0,
                "crowd route leaves Ground support");
        return;
    }
    const auto support = fixture.provider->captureMotionConstraint(result.path);
    require(static_cast<bool>(support), "flight load support capture");
    for (std::size_t i = 1; i < result.path.points.size(); ++i)
        require(support->permitsSegment(result.path.points[i - 1].position,
                                        result.path.points[i].position,
                                        fixture.query.traversal.agentRadius),
                "crowd route violates flight body clearance");
}

void runCompute(const std::filesystem::path& input,
                const std::filesystem::path& report,
                const std::filesystem::path& fieldOutput,
                NavigationComputeBackend backend) {
    const auto caps =
        navigationComputeCapabilities(backend, IncrementalAlgorithm::batchBellmanFord);
    require(caps.support == NavigationComputeSupport::supported,
            "requested compute backend unavailable");
    if (backend == NavigationComputeBackend::vulkan)
        require(caps.hardware, "corpus requires actual GPU");
    const auto mesh = bts_scene::readObj(input);
    auto changed = mesh;
    const auto& triangle = mesh.triangles[mesh.triangles.size() / 2];
    const auto center = (triangle.a + triangle.b + triangle.c) / 3.F;
    require(
        std::erase_if(changed.triangles,
                      [&](const auto& t) { return distance((t.a + t.b + t.c) / 3.F, center) < 3; })
            > 0,
        "actual geometry edit");
    std::ofstream csv(report);
    csv << "ground,edited,reverse,nodes,portals,field_ms,requests,successes,ledger_bytes\n";
    std::size_t total{};
    for (bool ground : {false, true}) {
        const auto original = world(mesh, ground), edited = world(changed, ground);
        auto ledger = std::make_shared<RetainedMemoryBudget>(256 * 1024 * 1024);
        auto settings = NavigationIncrementalSettings{}.expansions(10000000).memory(ledger);
        NavigationProviderRoutes reference(original.provider, settings, true);
        settings.strategy(IncrementalAlgorithm::batchBellmanFord).compute(backend);
        NavigationProviderRoutes candidate(original.provider, settings, true);
        for (bool isEdited : {false, true}) {
            const auto& fixture = isEdited ? edited : original;
            if (isEdited) {
                require(reference.source(fixture.provider), "reference source");
                require(candidate.source(fixture.provider), "compute source");
            }
            auto query = fixture.query;
            query.search.maximumExpandedNodes = 10000000;
            query.execution.memoryBudget = ledger;
            for (bool reverse : {false, true}) {
                const auto goal = original.sources[original.sources.size() * (reverse ? 1 : 3) / 4];
                const auto expected = reference.field(goal, query);
                const auto begin = Clock::now();
                const auto actual = candidate.field(goal, query);
                const auto fieldMs =
                    std::chrono::duration<double, std::milli>(Clock::now() - begin).count();
                require(expected.info.status == PathStatus::success
                            && actual.info.status == PathStatus::success,
                        "complete external fields");
                require(actual.entries.size() == expected.entries.size(), "external field size");
                for (std::size_t i = 0; i < actual.entries.size(); ++i) {
                    const auto& a = actual.entries[i];
                    const auto& b = expected.entries[i];
                    require(a.node == b.node && a.next == b.next && a.portalIndex == b.portalIndex,
                            "external exact portal tie");
                    require(std::bit_cast<std::uint64_t>(a.cost)
                                == std::bit_cast<std::uint64_t>(b.cost),
                            "external binary64 parity");
                }
                if (!isEdited && !reverse) {
                    auto visualOutput = fieldOutput;
                    if (ground)
                        visualOutput += ".ground.csv";
                    std::ofstream field(visualOutput);
                    field << std::setprecision(17) << "node,next,x,y,z,cost,dx,dy,dz,reachable\n";
                    for (const auto& e : actual.entries)
                        field << e.node << ',' << e.next << ',' << e.position.x << ','
                              << e.position.y << ',' << e.position.z << ',' << e.cost << ','
                              << e.direction.x << ',' << e.direction.y << ',' << e.direction.z
                              << ',' << e.reachable << '\n';
                }
                std::size_t successes{};
                for (std::size_t i = 0; i < 32; ++i) {
                    const auto start = original.sources[(i * original.sources.size() / 32
                                                         + original.sources.size() / 8)
                                                        % original.sources.size()];
                    const auto a = candidate.find(start, goal, query),
                               b = reference.find(start, goal, query);
                    require(a.status == b.status, "external physical status parity");
                    if (a) {
                        ++successes;
                        require(a.path.cost == b.path.cost, "physical materialization cost parity");
                        require(a.path.points.size() == b.path.points.size(),
                                "physical route point count");
                        for (std::size_t j = 0; j < a.path.points.size(); ++j)
                            require(a.path.points[j].position == b.path.points[j].position,
                                    "physical route points exact");
                        certify(fixture, a, ground);
                    }
                    ++total;
                }
                require(candidate.field(goal, query).info.expandedNodes == 0,
                        "warm field has no resubmission");
                {
                    NavigationProviderRoutes copy(candidate);
                    require(copy.field(goal, query).info.expandedNodes == 0,
                            "copied field retained");
                }
                csv << ground << ',' << isEdited << ',' << reverse << ',' << actual.info.nodeCount
                    << ',' << actual.info.portalCount << ',' << fieldMs << ",32," << successes
                    << ',' << ledger->used() << '\n';
            }
        }
    }
    std::cout << caps.device << " external physical requests=" << total
              << " exact CPU/compute and body certificates\n";
}
} // namespace
int main(int argc, char** argv) {
    try {
        if (argc < 4)
            return 2;
        const auto backend = argc > 4 && std::string(argv[4]) == "vulkan"
                                 ? NavigationComputeBackend::vulkan
                                 : NavigationComputeBackend::cpu;
        runCompute(argv[1], argv[2], argv[3], backend);
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
