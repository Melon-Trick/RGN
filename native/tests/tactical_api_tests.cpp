
#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/plugins/plugin_geometry_conversion.h>
#include <beyond_the_stars/engine/world/volume_registry.h>
#include <beyond_the_stars/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_planner.h>
#include <beyond_the_stars/planning/tactical/navigation_tactical_reasoning.h>
#include <beyond_the_stars/planning/tactical/tactical_setup.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <vector>

using namespace beyond_the_stars;
namespace {
void check(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
using Result = std::unique_ptr<BtsTacticalResult, decltype(&bts_navigation_tactical_destroy)>;
Result build(const BtsSpatialQueries& source, const BtsTacticalSettings& config) {
    BtsTacticalResult* value{};
    check(bts_navigation_tactical_create(&source, &config, &value) == 0 && value, "tactical owner");
    return {value, bts_navigation_tactical_destroy};
}
void run() {
    const auto volume = Volume::empty({{-4, -4, -4}, {4, 4, 4}}, {1, 0, 4096});
    check(static_cast<bool>(volume), "volume");
    volume.volume->setOccupied({{-.1F, -1, -4}, {.1F, 1, 4}}, true);
    BtsSpatialQueries source{volume.volume};
    const auto config = tacticalBuildSettings([](auto& s) {
        s.maximumEnumeratedVoxels(4096)
            .maximumRegions(128)
            .maximumVisibilityPairs(10000)
            .buildVisibility(true);
    });
    BtsTacticalSettings input = BTS_TACTICAL_SETTINGS_INIT;
    input.maximum_enumerated_voxels = config.maximumEnumeratedVoxels;
    input.maximum_regions = config.maximumRegions;
    input.maximum_visibility_pairs = config.maximumVisibilityPairs;
    for (const bool visibility : {false, true}) {
        input.build_visibility = visibility ? 1 : 0;
        auto nativeConfig = config;
        nativeConfig.buildVisibility = visibility;
        const auto expected = NavigationTacticalReasoning{}.build(*volume.volume, nativeConfig);
        check(static_cast<bool>(expected) && expected.data.regions.size() > 1,
              "partitioned native graph");
        const auto actual = build(source, input);
        BtsTacticalInfo info = BTS_TACTICAL_INFO_INIT;
        check(bts_navigation_tactical_info(actual.get(), &info) == 0
                  && info.status == BTS_TACTICAL_SUCCESS && info.volume == expected.data.volume
                  && info.revision == expected.data.volumeRevision
                  && info.region_count == expected.data.regions.size(),
              "native graph identity and count");
        for (std::size_t i = 0; i < expected.data.regions.size(); ++i) {
            BtsTacticalRegion region = BTS_TACTICAL_REGION_INIT;
            const auto& native = expected.data.regions[i];
            check(bts_navigation_tactical_region(actual.get(), i, &region) == 0
                      && region.id == native.id
                      && plugin_detail::convert(region.center) == native.center
                      && region.voxel_count == native.voxelCount
                      && plugin_detail::convert(region.bounds.min) == native.bounds.min
                      && plugin_detail::convert(region.bounds.max) == native.bounds.max,
                  "region geometry parity");
            for (const bool visible : {false, true}) {
                const auto& edges = visible ? native.visible : native.adjacent;
                check((visible ? region.visible_count : region.adjacent_count) == edges.size(),
                      "edge counts");
                std::vector<uint32_t> values(edges.size());
                check(bts_navigation_tactical_region_indices(
                          actual.get(), i, visible ? 1 : 0, 0, values.size(), values.data())
                              == 0
                          && values == edges,
                      "exact ordered edges");
            }
        }
        const std::array<Vec3, 2> observers{Vec3{-3, 0, 0}, Vec3{3, 0, 0}};
        const std::array<BtsVec3, 2> inputObservers{plugin_detail::convert(observers[0]),
                                                    plugin_detail::convert(observers[1])};
        for (uint32_t mode = 0; mode < 3; ++mode) {
            const auto nativeQuery = tacticalQuery([&](auto& s) {
                s.origin({-3, 0, 0})
                    .observers(observers)
                    .visibility(static_cast<VisibilityPreference>(mode))
                    .distanceWeight(-.5F)
                    .visibilityWeight(2)
                    .spaceWeight(.25F)
                    .maximumResults(1000);
            });
            BtsTacticalQuery query = BTS_TACTICAL_QUERY_INIT;
            query.origin = plugin_detail::convert(nativeQuery.origin);
            query.observers = inputObservers.data();
            query.observer_count = inputObservers.size();
            query.visibility = mode;
            query.distance_weight = nativeQuery.distanceWeight;
            query.visibility_weight = nativeQuery.visibilityWeight;
            query.space_weight = nativeQuery.spaceWeight;
            query.maximum_results = nativeQuery.maximumResults;
            const auto expectedCandidates =
                NavigationTacticalReasoning{}.findBest(*volume.volume, expected.data, nativeQuery);
            std::vector<BtsTacticalCandidate> output(expected.data.regions.size());
            uint64_t count{};
            check(bts_navigation_tactical_find_best(
                      actual.get(), &query, output.data(), output.size(), &count)
                          == 0
                      && count == expectedCandidates.size(),
                  "candidate count with capacity capped to region count");
            for (std::size_t i = 0; i < expectedCandidates.size(); ++i) {
                const auto& e = expectedCandidates[i];
                const auto& a = output[i];
                check(a.region == e.region && plugin_detail::convert(a.position) == e.position
                          && a.score == e.score
                          && a.visible_observer_count == e.visibleObserverCount,
                      "exact ranking parity");
            }
            query.visibility = 99;
            auto invalid = nativeQuery;
            // Deliberate unknown enumerator: verify the public validity contract rejects it.
            // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange)
            invalid.visibility = static_cast<VisibilityPreference>(3);
            check(!invalid.valid()
                      && NavigationTacticalReasoning{}
                             .findBest(*volume.volume, expected.data, invalid)
                             .empty(),
                  "native unsupported visibility mode is refused");
            count = 77;
            check(bts_navigation_tactical_find_best(
                      actual.get(), &query, output.data(), output.size(), &count)
                          == BTS_NAVIGATION_INVALID_ARGUMENT
                      && count == 77,
                  "invalid mode is transactional");
        }
    }
    for (const auto limit : {0U, 1U}) {
        input.maximum_enumerated_voxels = limit;
        const auto failed = build(source, input);
        BtsTacticalInfo info = BTS_TACTICAL_INFO_INIT;
        check(bts_navigation_tactical_info(failed.get(), &info) == 0
                  && info.status
                         == (limit == 0 ? BTS_TACTICAL_INVALID_SETTINGS
                                        : BTS_TACTICAL_BUDGET_EXCEEDED),
              "owned failure status");
        uint64_t bytes{};
        check(bts_navigation_tactical_message(failed.get(), nullptr, 0, &bytes) == 0 && bytes > 0,
              "failure diagnostic");
    }
    input.maximum_enumerated_voxels = 4096;
    input.maximum_regions = 1;
    auto retained = build(source, input);
    BtsTacticalInfo info = BTS_TACTICAL_INFO_INIT;
    check(bts_navigation_tactical_info(retained.get(), &info) == 0 && info.region_count == 1,
          "region output cap");
    source.value.reset();
    check(volume.volume->setOccupied(Int3{0, 0, 0}, true), "source revision change");
    BtsTacticalQuery query = BTS_TACTICAL_QUERY_INIT;
    std::array<BtsTacticalCandidate, 1> candidates{};
    uint64_t count = 77;
    check(bts_navigation_tactical_find_best(
              retained.get(), &query, candidates.data(), candidates.size(), &count)
                  == BTS_NAVIGATION_NOT_READY
              && count == 77,
          "stale source explicitly refused");
    BtsTacticalRegion region = BTS_TACTICAL_REGION_INIT;
    check(bts_navigation_tactical_region(retained.get(), 0, &region) == 0,
          "retained graph remains readable");
}
} // namespace
int main() {
    try {
        run();
        std::cout << "Tactical ABI contracts passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
