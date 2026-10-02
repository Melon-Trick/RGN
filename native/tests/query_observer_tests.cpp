#include <rgn/native_api.h>
#include <rgn/plugin_api.h>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <limits>
#include <stdexcept>
namespace {
void check(bool condition, const char* text) {
    if (!condition)
        throw std::runtime_error(text);
}
struct State {
    std::atomic<int> retain, release, calls;
    RgnNavigationQueryObserver* handle{};
};
void retain(void* context) {
    ++static_cast<State*>(context)->retain;
}
void release(void* context) {
    ++static_cast<State*>(context)->release;
}
void expanded(void* context, std::uint64_t, RgnInt3, float) {
    auto& state = *static_cast<State*>(context);
    ++state.calls;
    if (state.handle) {
        auto* handle = state.handle;
        state.handle = nullptr;
        rgn_navigation_query_observer_destroy(handle);
    }
}
void run() {
    // Published 1.43 plugin prefix and async offsets must never move with an extension.
    static_assert(sizeof(RgnNavigationPathQuery) == 200);
    static_assert(offsetof(RgnPluginQueryConfiguration, slope_weight) == 208);
    static_assert(offsetof(RgnNavigationAsyncQuery, priority) == 208);
    State state;
    RgnQueryObserverSettings settings = RGN_QUERY_OBSERVER_SETTINGS_INIT;
    settings.user_data = &state;
    settings.expanded = expanded;
    settings.retain = retain;
    settings.release = release;
    RgnNavigationQueryObserver* observer{};
    check(rgn_navigation_query_observer_create(&settings, &observer) == RGN_NAVIGATION_SUCCESS,
          "observer create");
    RgnNavigationObservedPathQuery query{RGN_NAVIGATION_PATH_QUERY_INIT, observer, {}};
    query.path.struct_size = sizeof(query);
    RgnNavigationVolumeCreateInfo info = RGN_NAVIGATION_VOLUME_CREATE_INFO_INIT;
    info.bounds = {{0, 0, 0}, {8, 8, 8}};
    info.voxel_size = 1;
    RgnNavigationVolume* volume{};
    check(rgn_navigation_volume_create(&info, &volume) == RGN_NAVIGATION_SUCCESS, "volume");
    query.path.start = {1.5F, 1.5F, 1.5F};
    query.path.goal = {6.5F, 6.5F, 6.5F};
    RgnNavigationPath* path{};
    query.path.struct_size = sizeof(RgnNavigationPathQuery);
    check(rgn_navigation_path_find(volume, &query.path, &path) == RGN_NAVIGATION_SUCCESS,
          "old query");
    rgn_navigation_path_destroy(path);
    check(state.calls == 0, "old query read observer tail");
    query.path.struct_size = sizeof(query);
    state.handle = observer;
    check(rgn_navigation_path_find(volume, &query.path, &path) == RGN_NAVIGATION_SUCCESS,
          "observed query");
    check(state.calls > 1 && state.retain == 1 && state.release == 1 && !state.handle,
          "callback owner not retained independently of public handle");
    rgn_navigation_path_destroy(path);
    query.observer = nullptr;
    query.costs.slope_weight = std::numeric_limits<float>::quiet_NaN();
    query.path.struct_size = 208; // Exact ABI 1.44/1.46 prefix: no costs present.
    check(rgn_navigation_path_find(volume, &query.path, &path) == RGN_NAVIGATION_SUCCESS,
          "old observed prefix read cost tail");
    rgn_navigation_path_destroy(path);
    query.path.struct_size = sizeof(query);
    check(rgn_navigation_path_find(volume, &query.path, &path) == RGN_NAVIGATION_INVALID_ARGUMENT
              && !path,
          "nonfinite slope cost accepted");
    query.costs = {0, -1};
    check(rgn_navigation_path_find(volume, &query.path, &path) == RGN_NAVIGATION_INVALID_ARGUMENT
              && !path,
          "negative action cost accepted");
    rgn_navigation_volume_destroy(volume);
    settings.release = nullptr;
    check(rgn_navigation_query_observer_create(&settings, &observer)
                  == RGN_NAVIGATION_INVALID_ARGUMENT
              && !observer,
          "unpaired ownership accepted");
}
} // namespace
int main() {
    try {
        run();
        std::cout << "Query observer retention and frozen ABI contracts passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
