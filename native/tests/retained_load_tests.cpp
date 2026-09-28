#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/navigation/providers/volume_navigation_provider.h>
#include <beyond_the_stars/planning/incremental/navigation_provider_routes.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <ratio>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "../../tools/scene/obj_mesh.h"
#include "../benchmarks/allocation_probe.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/planning/core/i_navigation_provider.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/planning/core/query_options.h"
#include "beyond_the_stars/planning/incremental/navigation_incremental_routes.h"
#include "beyond_the_stars/world/volume/volume_build_settings.h"
#include "ground_path_evidence.h"
#include "ground_path_support.h"

using namespace beyond_the_stars;
namespace {
using Clock = std::chrono::steady_clock;
void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
struct Measurement {
    double milliseconds{};
    std::size_t allocations{}, bytes{};
};
template <class Operation>
auto measure(Operation&& operation) {
    struct Scope {
        Scope() {
            allocation_probe::allocations = allocation_probe::allocatedBytes = 0;
            allocation_probe::measuring = true;
        }
        Scope(const Scope&) = delete;
        Scope& operator=(const Scope&) = delete;
        Scope(Scope&&) = delete;
        Scope& operator=(Scope&&) = delete;
        ~Scope() {
            allocation_probe::measuring = false;
        }
    } scope;
    const auto start = Clock::now();
    auto result = operation();
    const auto elapsed = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
    return std::pair{
        std::move(result),
        Measurement{elapsed, allocation_probe::allocations, allocation_probe::allocatedBytes}};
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
void run(const std::filesystem::path& input,
         const std::filesystem::path& output,
         std::size_t maximum) {
    const auto mesh = bts_scene::readObj(input);
    auto changed = mesh;
    const auto& triangle = mesh.triangles[mesh.triangles.size() / 2];
    const auto edit = (triangle.a + triangle.b + triangle.c) / 3.F;
    const auto removed = std::erase_if(changed.triangles, [&](const auto& candidate) {
        return distance((candidate.a + candidate.b + candidate.c) / 3.F, edit) < 3;
    });
    require(removed > 0 && !changed.triangles.empty(),
            "load fixture must edit actual source geometry");
    std::ofstream csv(output);
    require(static_cast<bool>(csv), "load report writable");
    csv << "domain,edited,reverse,algorithm,agents,nodes,portals,field_ms,field_allocations,field_"
           "bytes,copy_ms,copy_bytes,ordinary_ms,retained_ms,success,expanded,reused,ledger_"
           "bytes\n";
    std::size_t compared{}, successes{}, repairs{};
    bool boundedCopies = true;
    for (const bool ground : {false, true}) {
        const auto original = world(mesh, ground), updated = world(changed, ground);
        for (const bool reverse : {false, true}) {
            const auto goal = original.sources[original.sources.size() * (reverse ? 1 : 3) / 4];
            for (const auto algorithm :
                 {IncrementalAlgorithm::reverseLpa, IncrementalAlgorithm::dStarLite}) {
                auto ledger = std::make_shared<RetainedMemoryBudget>(256 * 1024 * 1024);
                auto limits = NavigationIncrementalSettings{}
                                  .memory(ledger)
                                  .strategy(algorithm)
                                  .nodes(32768)
                                  .portals(800000)
                                  .expansions(32768);
                auto context =
                    std::make_unique<NavigationProviderRoutes>(original.provider, limits, true);
                for (const bool edited : {false, true}) {
                    const auto& fixture = edited ? updated : original;
                    Measurement copy;
                    if (edited) {
                        auto measured = measure(
                            [&] { return std::make_unique<NavigationProviderRoutes>(*context); });
                        context = std::move(measured.first);
                        copy = measured.second;
                        // Fixed overhead plus a per-node frontier allowance. Immutable edges
                        // must not be copied. This fixture uses no allocating host callbacks.
                        boundedCopies =
                            boundedCopies && copy.bytes <= 65536 + 128 * context->info().nodeCount;
                        require(context->source(fixture.provider),
                                "rebind copied field to edited terrain");
                    }
                    const auto measured =
                        measure([&] { return context->field(goal, fixture.query); });
                    const auto info = measured.first.info;
                    if (info.status != PathStatus::success)
                        std::cerr << "field domain=" << ground << " edited=" << edited
                                  << " status=" << static_cast<unsigned>(info.status)
                                  << " nodes=" << info.nodeCount << ' '
                                  << context->find(goal, goal, fixture.query).message << '\n';
                    require(info.status == PathStatus::success,
                            "complete shared field under original quotas");
                    repairs += edited && info.reusedNodes > 0;
                    for (const std::size_t count : {1U, 16U, 64U, 256U}) {
                        if (count > maximum)
                            continue;
                        double ordinaryMs{}, retainedMs{};
                        std::size_t successful{};
                        for (std::size_t i = 0; i < count; ++i) {
                            const auto index = (i * original.sources.size() / maximum
                                                + original.sources.size() / 8)
                                               % original.sources.size();
                            const auto start =
                                original
                                    .sources[reverse ? original.sources.size() - 1 - index : index];
                            PathResult expected, actual;
                            const auto reference = [&] {
                                auto timing = measure([&] {
                                    return fixture.provider->findPath(start, goal, fixture.query);
                                });
                                expected = std::move(timing.first);
                                ordinaryMs += timing.second.milliseconds;
                            };
                            const auto retained = [&] {
                                auto timing = measure(
                                    [&] { return context->find(start, goal, fixture.query); });
                                actual = std::move(timing.first);
                                retainedMs += timing.second.milliseconds;
                            };
                            if (i % 2 == 0) {
                                reference();
                                retained();
                            } else {
                                retained();
                                reference();
                            }
                            if (actual.status != expected.status)
                                std::cerr << "domain=" << ground << " edited=" << edited
                                          << " reverse=" << reverse << " source=" << start.x << ','
                                          << start.y << ',' << start.z << " goal=" << goal.x << ','
                                          << goal.y << ',' << goal.z
                                          << " expected=" << static_cast<unsigned>(expected.status)
                                          << " actual=" << static_cast<unsigned>(actual.status)
                                          << ' ' << actual.message << '\n';
                            require(actual.status == expected.status,
                                    "load reachability differs from ordinary search");
                            if (ground && actual
                                && ground_test::unsupportedPathPoints(actual.path)) {
                                const auto provider =
                                    std::static_pointer_cast<const GroundNavigationProvider>(
                                        fixture.provider);
                                ground_test::writeEvidence(output.string() + ".failure.json",
                                                           edited ? changed.triangles
                                                                  : mesh.triangles,
                                                           expected.path,
                                                           actual.path,
                                                           16,
                                                           provider->debugSnapshot().polygons,
                                                           {},
                                                           std::array{start, goal});
                                std::cerr << "support edited=" << edited << " reverse=" << reverse
                                          << " agent=" << i << " ordinary_unsupported="
                                          << ground_test::unsupportedPathPoints(expected.path)
                                          << '\n';
                                for (std::size_t p = 0; p < actual.path.points.size(); ++p)
                                    if (!ground_test::supportedPathPoint(actual.path, p)) {
                                        const auto v = actual.path.points[p].position;
                                        std::cerr << "point=" << p << " xyz=" << v.x << ',' << v.y
                                                  << ',' << v.z << '\n';
                                    }
                            }
                            certify(fixture, actual, ground);
                            if (ground && reverse && algorithm == IncrementalAlgorithm::reverseLpa
                                && count == 64 && i == (edited ? 17U : 3U)) {
                                const auto provider =
                                    std::static_pointer_cast<const GroundNavigationProvider>(
                                        fixture.provider);
                                ground_test::writeEvidence(
                                    output.string() + (edited ? ".origin.json" : ".sample.json"),
                                    edited ? changed.triangles : mesh.triangles,
                                    expected.path,
                                    actual.path,
                                    16,
                                    provider->debugSnapshot().polygons,
                                    {},
                                    std::array{start, goal});
                            }
                            ++compared;
                            successful += static_cast<bool>(actual);
                        }
                        successes += successful;
                        csv << (ground ? "ground" : "volume") << ',' << edited << ',' << reverse
                            << ',' << static_cast<unsigned>(algorithm) << ',' << count << ','
                            << info.nodeCount << ',' << info.portalCount << ','
                            << measured.second.milliseconds << ',' << measured.second.allocations
                            << ',' << measured.second.bytes << ',' << copy.milliseconds << ','
                            << copy.bytes << ',' << ordinaryMs << ',' << retainedMs << ','
                            << successful << ',' << info.expandedNodes << ',' << info.reusedNodes
                            << ',' << ledger->used() << '\n';
                        csv.flush();
                    }
                }
                require(ledger->used() > 0, "external graph and solver are charged");
                context->clear();
                require(ledger->used() == 0, "external graph clear releases every retained charge");
            }
        }
    }
    require(successes > 0 && repairs > 0,
            "load campaign must exercise successful routes and repairs");
    require(boundedCopies, "retained copy exceeds its per-node allocation allowance");
    std::cout << "requests=" << compared << " success=" << successes
              << " repaired_fields=" << repairs << " removed_triangles=" << removed << '\n';
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc == 4, "expected OBJ, CSV and maximum group size (64 or 256)");
        const std::string size(argv[3]);
        require(size == "64" || size == "256", "invalid maximum group size");
        run(argv[1], argv[2], size == "64" ? 64 : 256);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
