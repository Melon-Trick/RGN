
#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/plugins/plugin_geometry_conversion.h>
#include <beyond_the_stars/engine/world/volume_registry.h>
#include <beyond_the_stars/ffi/queries/path_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/queries/provider_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_planner.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/queries/navigation_reachability_query.h>
#include <beyond_the_stars/world/query/navigation_spatial_query.h>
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
#include <vector>

using namespace beyond_the_stars;
namespace {
void check(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
void run() {
    const auto built = Volume::empty({{0, 0, 0}, {8, 8, 8}}, {.5F, 0, 32768});
    check(static_cast<bool>(built), "volume");
    BtsNavigationVolume source{built.volume};
    BtsSpatialQueries live{built.volume};
    BtsNavigationProvider* provider{};
    BtsSpatialQueries* frozen{};
    check(bts_navigation_volume_capture_provider(&source, &provider) == 0, "capture");
    check(bts_navigation_provider_spatial_queries(provider, &frozen) == 0, "frozen queries");
    bts_navigation_provider_destroy(provider);
    for (int y = 0; y < built.volume->dimensions().y; ++y)
        for (int z = 0; z < built.volume->dimensions().z; ++z)
            check(built.volume->setOccupied(Int3{8, y, z}, true), "wall");
    BtsNavigationPathQuery query = BTS_NAVIGATION_PATH_QUERY_INIT;
    query.allow_partial = 1;
    QueryOptions options;
    options.search.allowPartial = true;
    const std::array<Vec3, 3> goals{Vec3{1.25F, 1.25F, 1.25F},
                                    Vec3{6.25F, 1.25F, 1.25F},
                                    Vec3{std::numeric_limits<float>::quiet_NaN(), 0, 0}};
    std::array<BtsVec3, 3> inputs{};
    for (std::size_t i = 0; i < goals.size(); ++i)
        inputs[i] = plugin_detail::convert(goals[i]);
    for (std::size_t origin = 0; origin < 2; ++origin) {
        query.start = inputs[origin];
        query.goal = inputs[1 - origin];
        BtsReachabilityDistance distance{};
        check(bts_navigation_spatial_path_length(&live, &query, &distance) == 0 && !distance.found,
              "partial result must not certify arrival in either direction");
        check(bts_navigation_spatial_path_length(frozen, &query, &distance) == 0 && distance.found,
              "old generation remains connected");
        std::array<BtsReachabilityDistance, 3> lengths{};
        check(bts_navigation_spatial_path_lengths(
                  &live, &query, inputs.data(), inputs.size(), lengths.data())
                  == 0,
              "length batch");
        const auto expected =
            NavigationReachabilityQuery::pathLengths(*built.volume, goals[origin], goals, options);
        for (std::size_t i = 0; i < expected.size(); ++i)
            check((lengths[i].found != 0) == expected[i].has_value()
                      && lengths[i].length == expected[i].value_or(0),
                  "ordered exact native distances");
    }
    BtsSpatialQuerySettings settings = BTS_SPATIAL_QUERY_SETTINGS_INIT;
    NavigationSpatialQuerySettings nativeSettings;
    settings.random_seed = 42;
    nativeSettings.randomSeed = 42;
    query.start = inputs[0];
    query.goal = inputs[0];
    BtsAabb region{{0, 0, 0}, {8, 8, 8}};
    std::array<BtsReachablePoint, 12> actual{};
    uint64_t count{};
    check(bts_navigation_spatial_random_reachable(
              &live, &query, &region, actual.size(), &settings, actual.data(), &count)
              == 0,
          "reachable samples");
    const auto expected = NavigationReachabilityQuery::randomPoints(
        *built.volume, goals[0], {{0, 0, 0}, {8, 8, 8}}, actual.size(), options, nativeSettings);
    check(count == expected.size() && count > 0 && count < actual.size(),
          "filtered subset without replacement");
    for (std::size_t i = 0; i < expected.size(); ++i)
        check(plugin_detail::convert(actual[i].position) == expected[i].position
                  && actual[i].path_length == expected[i].pathLength,
              "exact deterministic reachable samples");
    check(bts_navigation_spatial_path_lengths(&live, &query, nullptr, 0, nullptr) == 0,
          "empty batch");
    BtsReachabilityDistance sentinel{77, 99};
    check(bts_navigation_spatial_path_lengths(&live, &query, inputs.data(), UINT64_MAX, &sentinel)
                  == BTS_NAVIGATION_INVALID_ARGUMENT
              && sentinel.found == 99,
          "invalid batch does not write");
    BtsNavigationPath path;
    path.value.points = {{{0, 0, 0}}, {{2, 0, 0}}};
    BtsPathSamples* samples{};
    check(bts_navigation_path_sample(&path, .5F, 4, &samples) == BTS_NAVIGATION_BUDGET_EXCEEDED
              && !samples,
          "sampling quota fails without owner");
    check(bts_navigation_path_sample(&path, .5F, 5, &samples) == 0 && samples,
          "bounded sample owner");
    path.value = {};
    check(bts_navigation_path_samples_count(samples, &count) == 0 && count == 5,
          "samples survive path mutation");
    std::array<BtsVec3, 5> sampled{};
    check(bts_navigation_path_samples_copy(samples, 0, count, sampled.data()) == 0, "sample copy");
    for (std::size_t i = 0; i < sampled.size(); ++i)
        check(sampled[i].x == static_cast<float>(i) * .5F && sampled[i].y == 0 && sampled[i].z == 0,
              "arc positions");
    check(bts_navigation_path_samples_copy(samples, 4, 2, sampled.data())
                  == BTS_NAVIGATION_INVALID_ARGUMENT
              && sampled[0].x == 0,
          "sample range transactional");
    bts_navigation_path_samples_destroy(samples);
    check(bts_navigation_path_sample(&path, 0, 5, &samples) == BTS_NAVIGATION_INVALID_ARGUMENT
              && !samples,
          "spacing validation");
    bts_navigation_spatial_destroy(frozen);
}
} // namespace
int main() {
    try {
        run();
        std::cout << "Reachability ABI contracts passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
