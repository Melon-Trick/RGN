#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/world/volume_registry.h>
#include <beyond_the_stars/ffi/queries/path_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/navigation_planner.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/post_processing/navigation_path_post_processor.h>
#include <beyond_the_stars/planning/post_processing/path_optimization_cost.h>
#include <beyond_the_stars/planning/post_processing/path_optimization_stages.h>
#include <beyond_the_stars/planning/post_processing/path_optimization_strategy.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string_view>
#include <utility>
using namespace beyond_the_stars;
namespace {
void check(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
void optimizationContracts() {
    using namespace post_processing_detail;
    const auto volume = Volume::empty({{0, 0, 0}, {8, 8, 8}}, {.5F}).volume;
    Path source;
    for (const auto position : std::array{Vec3{1, 1, 1}, Vec3{3, 3, 1}, Vec3{5, 1, 1}})
        source.points.push_back({position, volume->id(), *volume->worldToVoxel(position)});
    QueryOptions options;
    options.traversal.agentRadius = .1F;
    options.postProcessing.shortcutPath = false;
    options.postProcessing.smoothingSubdivisions = 0;
    options.postProcessing.postProcessCostTolerance = 1;
    const auto shortcut = pathOptimizationStrategy(PathOptimizationAlgorithm::shortcut);
    const auto smoothing = pathOptimizationStrategy(PathOptimizationAlgorithm::uniformCatmullRom);
    check(shortcut && smoothing && shortcut != smoothing, "distinct optimization registrations");
    // Deliberately exercise the unknown-id rejection contract.
    // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange)
    check(!pathOptimizationStrategy(static_cast<PathOptimizationAlgorithm>(255)),
          "unknown optimization rejected");
    for (const auto algorithm : {shortcut, smoothing}) {
        auto disabled = source;
        algorithm(disabled, *volume, options);
        check(disabled.points.size() == source.points.size()
                  && disabled.postProcess.validationSamples == 0,
              "disabled strategy performs no validation work");
        for (std::size_t index = 0; index < source.points.size(); ++index)
            check(disabled.points[index].position == source.points[index].position,
                  "disabled strategy preserves geometry");
    }
    options.postProcessing.smoothingSubdivisions = 2;
    for (int direction = 0; direction < 2; ++direction) {
        auto smoothed = source;
        smoothing(smoothed, *volume, options);
        check(smoothed.points.size() == 5 && smoothed.postProcess.smoothingAttempts == 2
                  && smoothed.postProcess.acceptedSmoothSegments == 2,
              "uniform Catmull-Rom accepted spans");
        const float firstX = direction == 0 ? 1.875F : 4.125F;
        const float lastX = direction == 0 ? 4.125F : 1.875F;
        check(smoothed.points[1].position == Vec3{firstX, 2.125F, 1}
                  && smoothed.points[3].position == Vec3{lastX, 2.125F, 1}
                  && smoothed.points.front().position == source.points.front().position
                  && smoothed.points.back().position == source.points.back().position,
              "uniform knot characterization and endpoints in both directions");
        check(NavigationPathPostProcessor::validate(smoothed, *volume, options),
              "generated chords remain certified");
        auto costly = source;
        auto strict = options;
        strict.postProcessing.postProcessCostTolerance = 0;
        smoothing(costly, *volume, strict);
        check(costly.points.size() == source.points.size()
                  && costly.postProcess.acceptedSmoothSegments == 0,
              "costlier curve falls back to source spans");
        for (std::size_t index = 0; index < source.points.size(); ++index)
            check(costly.points[index].position == source.points[index].position,
                  "cost refusal preserves source spans");
        auto combined = source;
        auto enabled = options;
        enabled.postProcessing.shortcutPath = true;
        PathOptimizationStages::apply(combined, *volume, enabled);
        check(combined.points.size() == 2 && combined.postProcess.acceptedShortcuts == 1
                  && combined.postProcess.smoothingAttempts == 0
                  && combined.points.front().position == source.points.front().position
                  && combined.points.back().position == source.points.back().position,
              "pipeline simplifies before fitting while preserving endpoints");
        std::reverse(source.points.begin(), source.points.end());
    }
    for (const auto invalid :
         {std::numeric_limits<float>::infinity(), std::numeric_limits<float>::quiet_NaN()}) {
        check(!acceptsOptimizationCost(invalid, 1, options)
                  && !acceptsOptimizationCost(1, invalid, options),
              "shared acceptance refuses nonfinite costs");
    }
    auto shortPath = source;
    shortPath.points.resize(2);
    options.postProcessing.shortcutPath = true;
    PathOptimizationStages::apply(shortPath, *volume, options);
    check(shortPath.points.size() == 2 && shortPath.postProcess.validationSamples == 0,
          "short paths are unchanged by every strategy");
}
void run() {
    auto volume = Volume::empty({{0, 0, 0}, {8, 8, 8}}, {.5F}).volume;
    BtsSpatialQueries live{volume}, frozen{volume->immutableSnapshot()};
    QueryOptions options;
    options.traversal.agentRadius = .1F;
    BtsNavigationPathQuery query = BTS_NAVIGATION_PATH_QUERY_INIT;
    query.agent_radius = .1F;
    query.start = {1.25F, 1.25F, 1.25F};
    query.goal = {6.25F, 1.25F, 1.25F};
    BtsSegmentEvaluation result = BTS_SEGMENT_EVALUATION_INIT;
    const auto native = NavigationPathPostProcessor::evaluateSegment(
        *volume, {1.25F, 1.25F, 1.25F}, {6.25F, 1.25F, 1.25F}, options);
    check(bts_navigation_spatial_evaluate_segment(&live, &query, &result) == 0 && result.valid
              && result.cost == native.cost && result.minimum_clearance == native.minimumClearance
              && result.validation_samples == native.validationSamples,
          "segment native parity");
    BtsNavigationPath path;
    path.value.points.resize(3);
    path.value.points[0].position = {1.25F, 1.25F, 1.25F};
    path.value.points[1].position = {3.25F, 2.25F, 1.25F};
    path.value.points[2].position = {6.25F, 1.25F, 1.25F};
    for (int direction = 0; direction < 2; ++direction) {
        auto expected = path.value;
        std::size_t samples{};
        const auto valid =
            NavigationPathPostProcessor::validate(expected, *volume, options, &samples);
        BtsPathValidation validation = BTS_PATH_VALIDATION_INIT;
        check(bts_navigation_spatial_validate_path(&live, &path, &query, &validation) == 0
                  && validation.valid == valid && validation.validation_samples == samples,
              "validation parity");
        const auto processed = NavigationPathPostProcessor::process(expected, *volume, options);
        BtsNavigationPath* actual{};
        check(processed && bts_navigation_spatial_process_path(&live, &path, &query, &actual) == 0,
              "post-process accepted");
        check(actual->value.points.size() == expected.points.size()
                  && actual->value.length == expected.length && path.value.points.size() == 3,
              "copy semantics");
        for (std::size_t i = 0; i < expected.points.size(); ++i)
            check(actual->value.points[i].position == expected.points[i].position,
                  "native processed geometry");
        check(actual->value.postProcess.validationSamples == expected.postProcess.validationSamples,
              "native work counters");
        bts_navigation_path_destroy(actual);
        std::swap(path.value.points.front(), path.value.points.back());
    }
    path.value.discontinuities.emplace_back();
    BtsNavigationPath* refused{};
    check(bts_navigation_spatial_process_path(&live, &path, &query, &refused)
                  == BTS_NAVIGATION_NOT_READY
              && !refused && path.value.discontinuities.size() == 1,
          "action path transactional refusal");
    path.value.discontinuities.clear();
    path.value.topology.emplace_back();
    check(bts_navigation_spatial_process_path(&live, &path, &query, &refused)
                  == BTS_NAVIGATION_NOT_READY
              && !refused,
          "topology refusal");
    path.value.topology.clear();
    for (int y = 0; y < 16; ++y)
        for (int z = 0; z < 16; ++z)
            volume->setOccupied(Int3{8, y, z}, true);
    BtsPathValidation validation = BTS_PATH_VALIDATION_INIT;
    check(bts_navigation_spatial_validate_path(&live, &path, &query, &validation) == 0
              && !validation.valid,
          "live edit blocks path");
    check(bts_navigation_spatial_validate_path(&frozen, &path, &query, &validation) == 0
              && validation.valid,
          "captured generation unchanged");
    result.cost = 123;
    query.struct_version = 99;
    check(bts_navigation_spatial_evaluate_segment(&live, &query, &result)
                  == BTS_NAVIGATION_INVALID_ARGUMENT
              && result.cost == 123,
          "invalid request leaves output untouched");
}
} // namespace
int main() {
    try {
        optimizationContracts();
        run();
        std::cout << "Post-processing API contracts passed\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
