#include <beyond_the_stars/engine/registry/compiled_query_pipeline.h>
#include <beyond_the_stars/engine/registry/navigation_planner_registry.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/planning/core/query_options.h>

#include <exception>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <utility>
namespace {
void check(bool condition, const char* text) {
    if (!condition)
        throw std::runtime_error(text);
}
void run() {
    BtsNavigationPlanner* planner{};
    check(bts_navigation_planner_builtin(BTS_NAVIGATION_SEARCH_A_STAR, &planner)
              == BTS_NAVIGATION_SUCCESS,
          "planner");
    BtsNavigationPathQuery query = BTS_NAVIGATION_PATH_QUERY_INIT;
    query.maximum_expanded_nodes = 4096;
    query.maximum_corridor_cells = 128;
    BtsNavigationQueryPipeline* pipeline{};
    check(bts_navigation_pipeline_create(planner, &query, &pipeline) == BTS_NAVIGATION_SUCCESS,
          "compile");
    bts_navigation_planner_destroy(planner);
    query.maximum_expanded_nodes = 1; // Caller edits cannot change a compiled pipeline.
    BtsNavigationVolumeCreateInfo info = BTS_NAVIGATION_VOLUME_CREATE_INFO_INIT;
    info.bounds = {{0, 0, 0}, {8, 8, 8}};
    info.voxel_size = 1;
    BtsNavigationVolume* volume{};
    check(bts_navigation_volume_create(&info, &volume) == BTS_NAVIGATION_SUCCESS, "volume");
    BtsVec3 start{1.5F, 1.5F, 1.5F}, goal{6.5F, 6.5F, 6.5F};
    for (int direction = 0; direction < 2; ++direction) {
        BtsNavigationPath* path{};
        check(bts_navigation_pipeline_find_path(pipeline, volume, &start, &goal, &path)
                  == BTS_NAVIGATION_SUCCESS,
              "execute");
        bts_navigation_path_destroy(path);
        std::swap(start, goal);
    }
    BtsNavigationPath* path{};
    start.x = std::numeric_limits<float>::quiet_NaN();
    check(bts_navigation_pipeline_find_path(pipeline, volume, &start, &goal, &path)
                  == BTS_NAVIGATION_INVALID_ARGUMENT
              && !path,
          "invalid endpoints");
    bts_navigation_volume_destroy(volume);
    bts_navigation_pipeline_destroy(pipeline);
    using namespace beyond_the_stars;
    QueryOptions invalid;
    invalid.search.maximumExpandedNodes = 0;
    auto result = NavigationQueryCompiler::compile(
        makeVolumePlannerDescriptor(SearchAlgorithm::aStar), invalid);
    check(!result && result.error == NavigationPipelineCompileError::invalidOptions,
          "invalid compile options");
}
} // namespace
int main() {
    try {
        run();
        std::cout << "Compiled host pipeline contracts passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
