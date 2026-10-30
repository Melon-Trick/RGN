#include <rgn/engine/registry/compiled_query_pipeline.h>
#include <rgn/engine/registry/navigation_planner_registry.h>
#include <rgn/native_api.h>
#include <rgn/planning/core/query_options.h>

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
    RgnNavigationPlanner* planner{};
    check(rgn_navigation_planner_builtin(RGN_NAVIGATION_SEARCH_A_STAR, &planner)
              == RGN_NAVIGATION_SUCCESS,
          "planner");
    RgnNavigationPathQuery query = RGN_NAVIGATION_PATH_QUERY_INIT;
    query.maximum_expanded_nodes = 4096;
    query.maximum_corridor_cells = 128;
    RgnNavigationQueryPipeline* pipeline{};
    check(rgn_navigation_pipeline_create(planner, &query, &pipeline) == RGN_NAVIGATION_SUCCESS,
          "compile");
    rgn_navigation_planner_destroy(planner);
    query.maximum_expanded_nodes = 1; // Caller edits cannot change a compiled pipeline.
    RgnNavigationVolumeCreateInfo info = RGN_NAVIGATION_VOLUME_CREATE_INFO_INIT;
    info.bounds = {{0, 0, 0}, {8, 8, 8}};
    info.voxel_size = 1;
    RgnNavigationVolume* volume{};
    check(rgn_navigation_volume_create(&info, &volume) == RGN_NAVIGATION_SUCCESS, "volume");
    RgnVec3 start{1.5F, 1.5F, 1.5F}, goal{6.5F, 6.5F, 6.5F};
    for (int direction = 0; direction < 2; ++direction) {
        RgnNavigationPath* path{};
        check(rgn_navigation_pipeline_find_path(pipeline, volume, &start, &goal, &path)
                  == RGN_NAVIGATION_SUCCESS,
              "execute");
        rgn_navigation_path_destroy(path);
        std::swap(start, goal);
    }
    RgnNavigationPath* path{};
    start.x = std::numeric_limits<float>::quiet_NaN();
    check(rgn_navigation_pipeline_find_path(pipeline, volume, &start, &goal, &path)
                  == RGN_NAVIGATION_INVALID_ARGUMENT
              && !path,
          "invalid endpoints");
    rgn_navigation_volume_destroy(volume);
    rgn_navigation_pipeline_destroy(pipeline);
    using namespace rgn;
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
