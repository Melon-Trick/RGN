#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/plugin_api.h>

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
    BtsNavigationQueryObserver* handle{};
};
void retain(void* context) {
    ++static_cast<State*>(context)->retain;
}
void release(void* context) {
    ++static_cast<State*>(context)->release;
}
void expanded(void* context, std::uint64_t, BtsInt3, float) {
    auto& state = *static_cast<State*>(context);
    ++state.calls;
    if (state.handle) {
        auto* handle = state.handle;
        state.handle = nullptr;
        bts_navigation_query_observer_destroy(handle);
    }
}
void run() {
    // Published 1.43 plugin prefix and async offsets must never move with an extension.
    static_assert(sizeof(BtsNavigationPathQuery) == 200);
    static_assert(offsetof(BtsPluginQueryConfiguration, slope_weight) == 208);
    static_assert(offsetof(BtsNavigationAsyncQuery, priority) == 208);
    State state;
    BtsQueryObserverSettings settings = BTS_QUERY_OBSERVER_SETTINGS_INIT;
    settings.user_data = &state;
    settings.expanded = expanded;
    settings.retain = retain;
    settings.release = release;
    BtsNavigationQueryObserver* observer{};
    check(bts_navigation_query_observer_create(&settings, &observer) == BTS_NAVIGATION_SUCCESS,
          "observer create");
    BtsNavigationObservedPathQuery query{BTS_NAVIGATION_PATH_QUERY_INIT, observer, {}};
    query.path.struct_size = sizeof(query);
    BtsNavigationVolumeCreateInfo info = BTS_NAVIGATION_VOLUME_CREATE_INFO_INIT;
    info.bounds = {{0, 0, 0}, {8, 8, 8}};
    info.voxel_size = 1;
    BtsNavigationVolume* volume{};
    check(bts_navigation_volume_create(&info, &volume) == BTS_NAVIGATION_SUCCESS, "volume");
    query.path.start = {1.5F, 1.5F, 1.5F};
    query.path.goal = {6.5F, 6.5F, 6.5F};
    BtsNavigationPath* path{};
    query.path.struct_size = sizeof(BtsNavigationPathQuery);
    check(bts_navigation_path_find(volume, &query.path, &path) == BTS_NAVIGATION_SUCCESS,
          "old query");
    bts_navigation_path_destroy(path);
    check(state.calls == 0, "old query read observer tail");
    query.path.struct_size = sizeof(query);
    state.handle = observer;
    check(bts_navigation_path_find(volume, &query.path, &path) == BTS_NAVIGATION_SUCCESS,
          "observed query");
    check(state.calls > 1 && state.retain == 1 && state.release == 1 && !state.handle,
          "callback owner not retained independently of public handle");
    bts_navigation_path_destroy(path);
    query.observer = nullptr;
    query.costs.slope_weight = std::numeric_limits<float>::quiet_NaN();
    query.path.struct_size = 208; // Exact ABI 1.44/1.46 prefix: no costs present.
    check(bts_navigation_path_find(volume, &query.path, &path) == BTS_NAVIGATION_SUCCESS,
          "old observed prefix read cost tail");
    bts_navigation_path_destroy(path);
    query.path.struct_size = sizeof(query);
    check(bts_navigation_path_find(volume, &query.path, &path) == BTS_NAVIGATION_INVALID_ARGUMENT
              && !path,
          "nonfinite slope cost accepted");
    query.costs = {0, -1};
    check(bts_navigation_path_find(volume, &query.path, &path) == BTS_NAVIGATION_INVALID_ARGUMENT
              && !path,
          "negative action cost accepted");
    bts_navigation_volume_destroy(volume);
    settings.release = nullptr;
    check(bts_navigation_query_observer_create(&settings, &observer)
                  == BTS_NAVIGATION_INVALID_ARGUMENT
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
