
#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/plugins/plugin_geometry_conversion.h>
#include <beyond_the_stars/engine/world/volume_registry.h>
#include <beyond_the_stars/ffi/abi/budget_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/queries/provider_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/surface/surface_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_planner.h>
#include <beyond_the_stars/world/query/navigation_spatial_query.h>
#include <beyond_the_stars/world/query/spatial_query_setup.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>

using namespace beyond_the_stars;
namespace {
void check(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
BtsSpatialProjection output() {
    return BTS_SPATIAL_PROJECTION_INIT;
}
void same(const std::optional<NavigationProjection>& expected, const BtsSpatialProjection& actual) {
    check(actual.struct_size == sizeof(actual) && actual.struct_version == 1, "projection header");
    check(expected.has_value() == (actual.found != 0), "projection presence parity");
    if (expected) {
        check(expected->position == plugin_detail::convert(actual.position)
                  && expected->distance == actual.distance
                  && expected->voxel == Int3{actual.voxel.x, actual.voxel.y, actual.voxel.z},
              "projection geometry parity");
    }
}
void run() {
    const auto built = Volume::empty({{0, 0, 0}, {4, 4, 4}}, {.5F, 0, 32768});
    check(static_cast<bool>(built), "volume");
    BtsNavigationVolume source{built.volume};
    BtsSpatialQueries* live{};
    check(bts_navigation_volume_spatial_queries(&source, &live) == 0 && live, "live source");
    BtsNavigationProvider* provider{};
    check(bts_navigation_volume_capture_provider(&source, &provider) == 0, "capture");
    BtsSpatialQueries* frozen{};
    check(bts_navigation_provider_spatial_queries(provider, &frozen) == 0, "frozen source");
    bts_navigation_provider_destroy(provider);
    const auto native = spatialQuerySettings([](auto& s) {
        s.agentRadius(.1F)
            .maximumProjectionDistance(2)
            .maximumVisitedVoxels(500)
            .randomAttemptBudget(200)
            .randomSeed(UINT64_MAX)
            .scratch(nullptr);
    });
    BtsSpatialQuerySettings settings = BTS_SPATIAL_QUERY_SETTINGS_INIT;
    check(settings.random_seed == 0x4254534E41565155ULL, "unchanged default seed");
    settings.agent_radius = native.agentRadius;
    settings.maximum_projection_distance = native.maximumProjectionDistance;
    settings.maximum_visited_voxels = native.maximumVisitedVoxels;
    settings.random_attempt_budget = native.randomAttemptBudget;
    settings.random_seed = native.randomSeed;
    check(built.volume->setOccupied(Int3{2, 2, 2}, true), "edit after capture");
    const std::array<Vec3, 4> points{Vec3{1.25F, 1.25F, 1.25F},
                                     Vec3{2.25F, 2.25F, 2.25F},
                                     Vec3{-20, -20, -20},
                                     Vec3{.51F, 1.21F, 2.33F}};
    std::array<BtsVec3, 4> inputs{};
    std::array<uint32_t, 4> navigable{};
    std::array<BtsSpatialProjection, 4> projected{};
    for (std::size_t i = 0; i < points.size(); ++i)
        inputs[i] = plugin_detail::convert(points[i]);
    for (const float radius : {0.F, native.agentRadius, 5.F, -1.F}) {
        const auto expected = NavigationSpatialQuery::navigableBatch(*built.volume, points, radius);
        check(bts_navigation_spatial_navigable_batch(
                  live, inputs.data(), inputs.size(), radius, navigable.data())
                  == 0,
              "batch navigability");
        for (std::size_t i = 0; i < points.size(); ++i) {
            uint32_t scalar{};
            check(bts_navigation_spatial_navigable(live, &inputs[i], radius, &scalar) == 0
                      && (scalar != 0) == expected[i] && scalar == navigable[i],
                  "scalar batch clearance parity");
        }
    }
    uint32_t free{};
    check(bts_navigation_spatial_navigable(frozen, &inputs[0], 0, &free) == 0 && free,
          "captured generation is free");
    const auto expected = NavigationSpatialQuery::projectBatch(*built.volume, points, native);
    check(bts_navigation_spatial_project_batch(
              live, inputs.data(), inputs.size(), &settings, projected.data())
              == 0,
          "batch projection");
    for (std::size_t i = 0; i < points.size(); ++i) {
        same(expected[i], projected[i]);
        auto scalar = output();
        const auto status = bts_navigation_spatial_project(live, &inputs[i], &settings, &scalar);
        check(status == (expected[i] ? BTS_NAVIGATION_SUCCESS : BTS_NAVIGATION_NOT_READY),
              "scalar missing status");
        same(expected[i], scalar);
    }
    auto limited = settings;
    limited.maximum_projection_distance = 0;
    auto missing = output();
    check(bts_navigation_spatial_project(live, &inputs[0], &limited, &missing)
                  == BTS_NAVIGATION_NOT_READY
              && !missing.found,
          "distance refusal");
    limited.maximum_visited_voxels = 1;
    auto nativeLimited = native;
    nativeLimited.maximumProjectionDistance = 0;
    nativeLimited.maximumVisitedVoxels = 1;
    check(bts_navigation_spatial_project(live, &inputs[0], &limited, &missing)
              == BTS_NAVIGATION_NOT_READY,
          "work limit refusal");
    same(NavigationSpatialQuery::project(*built.volume, points[0], nativeLimited), missing);

    const BtsAabb region{{0, 0, 0}, {4, 4, 4}};
    std::array<BtsVec3, 12> random{};
    uint64_t count{};
    check(bts_navigation_spatial_random(
              live, &region, random.size(), &settings, random.data(), &count)
              == 0,
          "random sampling");
    const auto expectedRandom = NavigationSpatialQuery::randomNavigable(
        *built.volume, built.volume->volumeBounds(), random.size(), native);
    check(count == expectedRandom.size() && count == random.size(), "sample count");
    for (std::size_t i = 0; i < count; ++i)
        check(plugin_detail::convert(random[i]) == expectedRandom[i],
              "deterministic 64-bit seed parity");
    limited = settings;
    limited.random_attempt_budget = 1;
    random[1] = {91, 92, 93};
    check(
        bts_navigation_spatial_random(live, &region, random.size(), &limited, random.data(), &count)
                == 0
            && count <= 1 && random[1].x == 91,
        "bounded sampling does not overwrite tail");

    BtsRetainedBudget* budget{};
    check(bts_navigation_retained_budget_create(0, &budget) == 0, "scratch ledger");
    limited = settings;
    limited.scratch_budget = budget;
    projected[0].found = 91;
    projected[1].found = 92;
    check(bts_navigation_spatial_project_batch(
              live, inputs.data(), inputs.size(), &limited, projected.data())
                  == BTS_NAVIGATION_BUDGET_EXCEEDED
              && projected[0].found == 91 && projected[1].found == 92,
          "scratch refusal leaves entire output batch unchanged");
    BtsRetainedBudgetInfo info{};
    info.struct_size = sizeof(info);
    info.struct_version = 1;
    check(bts_navigation_retained_budget_info(budget, &info) == 0 && info.used_bytes == 0,
          "no scratch leak");
    bts_navigation_retained_budget_destroy(budget);
    auto invalid = settings;
    invalid.struct_version = 99;
    check(bts_navigation_spatial_project_batch(
              live, inputs.data(), inputs.size(), &invalid, projected.data())
                  == BTS_NAVIGATION_INVALID_ARGUMENT
              && projected[0].found == 91,
          "invalid settings preserve output");
    check(bts_navigation_spatial_project_batch(live, nullptr, 0, &settings, nullptr) == 0
              && bts_navigation_spatial_navigable_batch(live, nullptr, 0, 0, nullptr) == 0,
          "empty batches");
    check(
        bts_navigation_spatial_navigable_batch(live, inputs.data(), UINT64_MAX, 0, navigable.data())
            == BTS_NAVIGATION_INVALID_ARGUMENT,
        "count overflow");
    const BtsVec3 nan{std::numeric_limits<float>::quiet_NaN(), 0, 0};
    check(bts_navigation_spatial_navigable(live, &nan, 0, &free) == 0 && !free,
          "nonfinite point refused");

    BtsNavigationProvider surface{std::make_shared<SurfaceNavigationProvider>()};
    BtsSpatialQueries* unsupported{};
    check(bts_navigation_provider_spatial_queries(&surface, &unsupported)
                  == BTS_NAVIGATION_NOT_SUPPORTED
              && !unsupported,
          "unsupported domain explicit");
    source.value.reset();
    check(bts_navigation_spatial_navigable(live, &inputs[0], 0, &free) == 0 && !free,
          "live ownership retained");
    bts_navigation_spatial_destroy(live);
    bts_navigation_spatial_destroy(frozen);
}
} // namespace
int main() {
    try {
        run();
        std::cout << "Spatial C/C++ ownership, projection, sampling and budget contracts passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
