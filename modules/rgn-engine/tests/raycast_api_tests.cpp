
#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/plugins/plugin_geometry_conversion.h>
#include <rgn/engine/world/volume_registry.h>
#include <rgn/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_planner.h>
#include <rgn/world/raycasting/navigation_multi_chunk_cone_caster.h>
#include <rgn/world/raycasting/navigation_multi_chunk_raycaster.h>
#include <rgn/world/raycasting/navigation_raycaster.h>
#include <rgn/world/raycasting/raycast_setup.h>
#include <rgn/world/volume/volume.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <memory>
#include <span>
#include <stdexcept>
#include <vector>

using namespace rgn;
namespace {
void check(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
void verifyRay(RgnRaycastResult* owner,
               const RaycastHit& expected,
               VolumeId volume,
               const std::vector<MultiChunkTraversalVoxel>& all) {
    RgnRaycastInfo info = RGN_RAYCAST_INFO_INIT;
    check(rgn_navigation_raycast_info(owner, &info) == 0, "ray info");
    check((info.blocked != 0) == expected.blocked && info.fraction == expected.fraction
              && plugin_detail::convert(info.position) == expected.position
              && plugin_detail::convert(info.normal) == expected.normal
              && Int3{info.voxel.x, info.voxel.y, info.voxel.z} == expected.voxel
              && info.visited_voxel_count == expected.visitedVoxelCount && info.volume == volume
              && info.traversal_count == all.size()
              && info.hit_traversal_count == expected.traversal.size(),
          "exact native hit metadata");
    std::vector<RgnVolumeVoxel> cells(all.size());
    check(rgn_navigation_raycast_traversal(owner, 0, 0, cells.size(), cells.data()) == 0,
          "all traversal");
    for (std::size_t i = 0; i < cells.size(); ++i)
        check(cells[i].volume == all[i].volume
                  && Int3{cells[i].voxel.x, cells[i].voxel.y, cells[i].voxel.z} == all[i].voxel,
              "volume-qualified traversal parity");
    cells.resize(expected.traversal.size());
    check(rgn_navigation_raycast_traversal(owner, 1, 0, cells.size(), cells.data()) == 0,
          "hit traversal");
    for (std::size_t i = 0; i < cells.size(); ++i)
        check(Int3{cells[i].voxel.x, cells[i].voxel.y, cells[i].voxel.z} == expected.traversal[i],
              "selected native traversal");
    RgnVolumeVoxel sentinel{91, {2, 3, 4}, 0};
    check(rgn_navigation_raycast_traversal(owner, 0, info.traversal_count, 1, &sentinel)
                  == RGN_NAVIGATION_INVALID_ARGUMENT
              && sentinel.volume == 91,
          "range failure is transactional");
    check(rgn_navigation_raycast_traversal(owner, 2, 0, 0, nullptr)
              == RGN_NAVIGATION_INVALID_ARGUMENT,
          "invalid traversal selection");
    rgn_navigation_raycast_destroy(owner);
}
void verifyCone(RgnConeCastResult* owner, const MultiChunkConeCastResult& expected) {
    RgnConeCastInfo info = RGN_CONE_CAST_INFO_INIT;
    check(rgn_navigation_cone_info(owner, &info) == 0
              && info.tested_voxel_count == expected.testedVoxelCount
              && info.voxel_count == expected.occupiedVoxels.size()
              && (info.truncated != 0) == expected.truncated,
          "native cone count and truncation parity");
    std::vector<RgnVolumeVoxel> cells(expected.occupiedVoxels.size());
    check(rgn_navigation_cone_voxels(owner, 0, cells.size(), cells.data()) == 0, "cone cells");
    for (std::size_t i = 0; i < cells.size(); ++i)
        check(cells[i].volume == expected.occupiedVoxels[i].volume
                  && Int3{cells[i].voxel.x, cells[i].voxel.y, cells[i].voxel.z}
                         == expected.occupiedVoxels[i].voxel,
              "ordered cone cells");
    RgnVolumeVoxel sentinel{91, {2, 3, 4}, 0};
    check(rgn_navigation_cone_voxels(owner, cells.size(), 1, &sentinel)
                  == RGN_NAVIGATION_INVALID_ARGUMENT
              && sentinel.volume == 91,
          "cone range validation");
    rgn_navigation_cone_destroy(owner);
}
void run() {
    auto a = Volume::empty({{0, 0, 0}, {4, 4, 4}}, {.5F, 0, 32768});
    auto b = Volume::empty({{4, 0, 0}, {8, 4, 4}}, {.5F, 0, 32768});
    check(a && b && a.volume->setOccupied(Int3{3, 1, 1}, true)
              && b.volume->setOccupied(Int3{1, 1, 1}, true),
          "occupied fixtures");
    RgnSpatialQueries first{a.volume}, second{b.volume};
    const std::array<const RgnSpatialQueries*, 2> sources{&first, &second};
    const std::array<std::shared_ptr<const Volume>, 2> immutable{a.volume, b.volume};
    const std::array<std::shared_ptr<Volume>, 2> mutableSources{a.volume, b.volume};
    const std::array<std::array<Vec3, 2>, 4> segments{
        {{Vec3{.25F, .75F, .75F}, Vec3{7.75F, .75F, .75F}},
         {Vec3{7.75F, .75F, .75F}, Vec3{.25F, .75F, .75F}},
         {Vec3{-5, -5, -5}, Vec3{-4, -5, -5}},
         {Vec3{.25F, .25F, .25F}, Vec3{.25F, .25F, .25F}}}};
    for (const auto& endpoints : segments)
        for (float radius : {0.F, .2F, 1.F, -1.F})
            for (bool collect : {false, true}) {
                const auto query = raycastQuery(endpoints[0], endpoints[1], [&](auto& s) {
                    s.start(endpoints[0])
                        .end(endpoints[1])
                        .radius(radius)
                        .collectTraversal(collect);
                });
                RgnRaycastQuery request = RGN_RAYCAST_QUERY_INIT;
                request.start = plugin_detail::convert(query.start);
                request.end = plugin_detail::convert(query.end);
                request.radius = query.radius;
                request.collect_traversal = query.collectTraversal ? 1U : 0U;
                const auto expected = NavigationRaycaster::trace(*a.volume, query);
                RgnRaycastResult* result{};
                check(rgn_navigation_spatial_trace(&first, &request, &result) == 0, "single trace");
                std::vector<MultiChunkTraversalVoxel> all;
                all.reserve(expected.traversal.size());
                for (auto cell : expected.traversal)
                    all.push_back({a.volume->id(), cell});
                verifyRay(result, expected, expected.blocked ? a.volume->id() : 0, all);
                const auto expectedMany = NavigationMultiChunkRaycaster::trace(
                    immutable, query.start, query.end, radius, collect);
                check(rgn_navigation_spatial_trace_many(
                          sources.data(), sources.size(), &request, &result)
                          == 0,
                      "multi trace");
                verifyRay(
                    result, expectedMany, expectedMany.volume, expectedMany.multiChunkTraversal);
            }
    for (std::size_t maximum : {std::size_t{0}, std::size_t{1}, std::size_t{20}}) {
        const auto query = coneCastQuery([&](auto& s) {
            s.origin({.25F, .75F, .75F})
                .direction({1, 0, 0})
                .length(8)
                .halfAngleRadians(.5F)
                .maximumResults(maximum);
        });
        RgnConeCastQuery request = RGN_CONE_CAST_QUERY_INIT;
        request.origin = plugin_detail::convert(query.cone.origin);
        request.direction = plugin_detail::convert(query.cone.direction);
        request.length = query.cone.length;
        request.half_angle_radians = query.cone.halfAngleRadians;
        request.maximum_results = query.maximumResults;
        const auto expected = NavigationMultiChunkConeCaster::cast(immutable, query);
        const auto historical =
            NavigationMultiChunkConeCaster::cast(mutableSources, query.cone, maximum);
        check(expected.testedVoxelCount == historical.testedVoxelCount
                  && expected.truncated == historical.truncated
                  && expected.occupiedVoxels.size() == historical.occupiedVoxels.size(),
              "immutable overload preserves historical result");
        for (std::size_t i = 0; i < expected.occupiedVoxels.size(); ++i)
            check(expected.occupiedVoxels[i].volume == historical.occupiedVoxels[i].volume
                      && expected.occupiedVoxels[i].voxel == historical.occupiedVoxels[i].voxel,
                  "immutable overload preserves cell order");
        RgnConeCastResult* result{};
        check(rgn_navigation_spatial_cone_many(sources.data(), sources.size(), &request, &result)
                  == 0,
              "multi cone");
        verifyCone(result, expected);
        const auto local = castCone(*a.volume, query);
        MultiChunkConeCastResult qualified;
        qualified.testedVoxelCount = local.testedVoxelCount;
        qualified.truncated = local.truncated;
        for (auto cell : local.occupiedVoxels)
            qualified.occupiedVoxels.push_back({a.volume->id(), cell});
        check(rgn_navigation_spatial_cone(&first, &request, &result) == 0, "single cone");
        verifyCone(result, qualified);
    }
    RgnRaycastQuery ray = RGN_RAYCAST_QUERY_INIT;
    RgnRaycastResult* hit{};
    check(rgn_navigation_spatial_trace_many(nullptr, 0, &ray, &hit) == 0, "empty sources");
    const auto empty = NavigationMultiChunkRaycaster::trace(
        std::span<const std::shared_ptr<const Volume>>{}, {}, {});
    verifyRay(hit, empty, 0, {});
    check(rgn_navigation_spatial_trace_many(sources.data(), UINT64_MAX, &ray, &hit)
                  == RGN_NAVIGATION_INVALID_ARGUMENT
              && !hit,
          "source count overflow");
    ray.collect_traversal = 2;
    check(rgn_navigation_spatial_trace(&first, &ray, &hit) == RGN_NAVIGATION_INVALID_ARGUMENT
              && !hit,
          "strict flags");
    RgnConeCastQuery invalidCone = RGN_CONE_CAST_QUERY_INIT;
    invalidCone.direction = {0, 0, 0};
    RgnConeCastResult* coneResult{};
    check(rgn_navigation_spatial_cone(&first, &invalidCone, &coneResult) == 0,
          "invalid geometry native semantics");
    verifyCone(coneResult, {});
}
} // namespace
int main() {
    try {
        run();
        std::cout << "Native raycast and cone ABI contracts passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
