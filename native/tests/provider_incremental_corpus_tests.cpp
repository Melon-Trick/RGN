#include <beyond_the_stars/navigation/providers/volume_navigation_provider.h>
#include <beyond_the_stars/planning/incremental/navigation_provider_routes.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <optional>
#include <ratio>
#include <stdexcept>
#include <vector>

#include "../../tools/scene/obj_mesh.h"
#include "beyond_the_stars/planning/core/query_options.h"
#include "beyond_the_stars/planning/incremental/navigation_incremental_routes.h"
#include "beyond_the_stars/world/volume/volume_build_settings.h"

using namespace beyond_the_stars;
namespace {
void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
double milliseconds(std::chrono::steady_clock::time_point before) {
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - before)
        .count();
}
void run(const std::filesystem::path& input, const std::filesystem::path& output) {
    const auto mesh = bts_scene::readObj(input);
    const auto extent = mesh.bounds.max - mesh.bounds.min;
    const float voxel = std::max({extent.x, extent.y, extent.z}) / 20.F;
    const Vec3 margin{voxel * 2, voxel * 2, voxel * 2};
    const auto built = Volume::build({mesh.bounds.min - margin, mesh.bounds.max + margin},
                                     TriangleSoup(mesh.triangles),
                                     VolumeBuildSettings{voxel});
    require(static_cast<bool>(built), "external voxel terrain build");
    auto volume = built.volume;
    auto provider = std::make_shared<VolumeNavigationProvider>(volume);
    std::vector<Vec3> nearWalls;
    const auto dimensions = volume->dimensions();
    for (int z = 0; z < dimensions.z; ++z)
        for (int y = 0; y < dimensions.y; ++y)
            for (int x = 0; x < dimensions.x; ++x) {
                const Int3 cell{x, y, z};
                if (volume->occupied(cell))
                    continue;
                bool neighbour{};
                for (const Int3 delta : {Int3{1, 0, 0},
                                         Int3{-1, 0, 0},
                                         Int3{0, 1, 0},
                                         Int3{0, -1, 0},
                                         Int3{0, 0, 1},
                                         Int3{0, 0, -1}})
                    neighbour |= volume->contains(cell + delta) && volume->occupied(cell + delta);
                if (neighbour)
                    nearWalls.push_back(volume->voxelCenter(cell));
            }
    require(nearWalls.size() >= 24, "corpus lacks near-obstacle source samples");
    QueryOptions options;
    options.search.algorithm = SearchAlgorithm::dijkstra;
    options.search.allowPartial = false;
    options.search.connectivity = 26;
    options.hierarchy.enabled = false;
    options.traversal.agentRadius = voxel * .15F;
    options.postProcessing.shortcutPath = false;
    options.postProcessing.smoothingSubdivisions = 0;
    auto limits = NavigationIncrementalSettings{}.nodes(32768).portals(800000).expansions(32768);
    std::ofstream csv(output);
    csv << "algorithm,flow,edited,reverse,request,kind,index,x,y,z,cost,expanded,reused,"
           "milliseconds\n";
    std::size_t successful{}, compared{}, obstructed{};
    for (const auto algorithm : {IncrementalAlgorithm::reverseLpa, IncrementalAlgorithm::dStarLite})
        for (const bool flow : {false, true}) {
            NavigationProviderRoutes retained(
                provider, NavigationIncrementalSettings{limits}.strategy(algorithm), flow);
            std::optional<Int3> changed;
            for (const bool edited : {false, true}) {
                if (edited && changed)
                    require(volume->setOccupied(*changed, true), "external terrain edit");
                for (const bool reverse : {false, true})
                    for (std::size_t i = 1; i <= 12; ++i) {
                        auto start = nearWalls[(nearWalls.size() * i) / 13];
                        auto goal = nearWalls[nearWalls.size() / 31];
                        if (reverse)
                            std::swap(start, goal);
                        auto before = std::chrono::steady_clock::now();
                        const auto expected = provider->findPath(start, goal, options);
                        const auto referenceMs = milliseconds(before);
                        before = std::chrono::steady_clock::now();
                        const auto actual = retained.find(start, goal, options);
                        const auto retainedMs = milliseconds(before);
                        if (actual.status != expected.status)
                            std::cerr << "expected=" << static_cast<int>(expected.status)
                                      << " actual=" << static_cast<int>(actual.status) << ' '
                                      << actual.message << '\n';
                        require(actual.status == expected.status,
                                "external fine reachability differs");
                        ++compared;
                        if (!actual)
                            continue;
                        require(std::abs(actual.path.cost - expected.path.cost)
                                    <= std::max(.001F, expected.path.cost * 1.e-5F),
                                "external fine optimal cost differs");
                        auto support = provider->captureMotionConstraint(actual.path);
                        require(static_cast<bool>(support), "external fine support capture");
                        for (std::size_t p = 1; p < actual.path.points.size(); ++p)
                            require(support->permitsSegment(actual.path.points[p - 1].position,
                                                            actual.path.points[p].position,
                                                            options.traversal.agentRadius),
                                    "external fine path violates radius");
                        obstructed +=
                            !support->permitsSegment(start, goal, options.traversal.agentRadius);
                        ++successful;
                        if (!edited && !changed && actual.path.points.size() > 4)
                            changed = volume->worldToVoxel(
                                actual.path.points[actual.path.points.size() / 2].position);
                        const auto emit = [&](const char* kind,
                                              std::size_t p,
                                              Vec3 position,
                                              float cost,
                                              std::size_t expanded,
                                              std::size_t reused,
                                              double elapsed) {
                            csv << static_cast<unsigned>(algorithm) << ',' << flow << ',' << edited
                                << ',' << reverse << ',' << i << ',' << kind << ',' << p << ','
                                << position.x << ',' << position.y << ',' << position.z << ','
                                << cost << ',' << expanded << ',' << reused << ',' << elapsed
                                << '\n';
                        };
                        emit("reference",
                             0,
                             start,
                             expected.path.cost,
                             expected.path.expandedNodes,
                             0,
                             referenceMs);
                        for (std::size_t p = 0; p < actual.path.points.size(); ++p)
                            emit("retained",
                                 p,
                                 actual.path.points[p].position,
                                 actual.path.cost,
                                 retained.info().expandedNodes,
                                 retained.info().reusedNodes,
                                 retainedMs);
                    }
            }
            require(changed.has_value(), "external fixture did not exercise an edited path cell");
            require(volume->setOccupied(*changed, false),
                    "restore external terrain between strategies");
        }
    require(successful >= 96 && obstructed >= 32,
            "external campaign must exercise real obstacle detours");
    std::cout << input.filename() << " compared=" << compared << " successful=" << successful
              << " obstructed=" << obstructed << '\n';
}
} // namespace
int main(int argc, char** argv) {
    try {
        if (argc != 3)
            throw std::runtime_error("expected corpus mesh and CSV output");
        run(argv[1], argv[2]);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
