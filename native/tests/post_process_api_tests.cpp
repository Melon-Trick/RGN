
#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/world/volume_registry.h>
#include <beyond_the_stars/ffi/queries/path_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_planner.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/post_processing/navigation_path_post_processor.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <algorithm>
#include <cstddef>
#include <exception>
#include <iostream>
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
        run();
        std::cout << "Post-processing API contracts passed\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
