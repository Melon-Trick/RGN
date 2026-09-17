#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/plugin_api.h>

#include <atomic>
#include <cstdint>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <vector>
namespace {
void check(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
struct Host {
    std::atomic<int> retained, released, calls;
    std::uint64_t revision{7};
    int failure{};
};
void retain(void* p) {
    ++static_cast<Host*>(p)->retained;
}
void release(void* p) {
    ++static_cast<Host*>(p)->released;
}
BtsPluginStatus revision(void* p, uint64_t* output) {
    auto& host = *static_cast<Host*>(p);
    if (host.failure == 3 || (host.failure == 4 && host.calls != 0))
        return BTS_PLUGIN_INTERNAL_ERROR;
    *output = host.revision;
    return BTS_PLUGIN_SUCCESS;
}
BtsPluginPathStatus query(void* p, const BtsPluginPathRequest* request) {
    auto& host = *static_cast<Host*>(p);
    ++host.calls;
    check(request->configuration && request->configuration->path.connectivity == 18,
          "complete query");
    if (host.failure == 1) {
        static_cast<void>(request->writer.append(request->writer.context, nullptr));
        return BTS_PLUGIN_PATH_SUCCESS;
    }
    if (host.failure == 2)
        ++host.revision;
    BtsPathPoint point{};
    point.position = request->start;
    point.clearance = 2;
    point.recommended_speed = 3;
    check(request->writer.append(request->writer.context, &point) == BTS_PLUGIN_SUCCESS,
          "append start");
    point.position = request->goal;
    check(request->writer.append(request->writer.context, &point) == BTS_PLUGIN_SUCCESS,
          "append goal");
    return BTS_PLUGIN_PATH_SUCCESS;
}
void run() {
    Host host;
    BtsPluginProviderDescriptor descriptor = BTS_PLUGIN_PROVIDER_DESCRIPTOR_INIT;
    descriptor.name = {"host", 4};
    descriptor.domain = 1;
    descriptor.bounds = {{0, 0, 0}, {10, 10, 10}};
    descriptor.user_data = &host;
    descriptor.plan = query;
    descriptor.checked_revision = revision;
    BtsNavigationProviderSettings settings = BTS_NAVIGATION_PROVIDER_SETTINGS_INIT;
    settings.descriptor = &descriptor;
    settings.user_data = &host;
    settings.retain = retain;
    settings.release = release;
    BtsNavigationProvider* provider{};
    check(bts_navigation_provider_create(&settings, &provider) == BTS_NAVIGATION_SUCCESS, "create");
    check(host.retained == 1 && host.released == 0, "retain once");
    descriptor.plan = nullptr; // descriptor copied; later caller mutation cannot affect the adapter
    BtsNavigationPathQuery request = BTS_NAVIGATION_PATH_QUERY_INIT;
    request.start = {1, 1, 1};
    request.goal = {8, 8, 8};
    request.connectivity = 18;
    BtsNavigationPath* path{};
    check(bts_navigation_provider_find_path(provider, &request, &path) == BTS_NAVIGATION_SUCCESS,
          "query");
    check(path != nullptr, "owned output");
    bts_navigation_path_destroy(path);
    for (int failure = 1; failure <= 4; ++failure) {
        host.failure = failure;
        host.calls = 0;
        path = nullptr;
        check(bts_navigation_provider_find_path(provider, &request, &path) != BTS_NAVIGATION_SUCCESS
                  && !path,
              "invalid writer/revision never publishes");
    }
    host.failure = 0;
    std::vector<std::thread> threads;
    threads.reserve(4);
    std::atomic<int> failed{};
    for (int i = 0; i < 4; ++i)
        threads.emplace_back([&] {
            for (int j = 0; j < 40; ++j) {
                BtsNavigationPath* result{};
                if (bts_navigation_provider_find_path(provider, &request, &result)
                    != BTS_NAVIGATION_SUCCESS)
                    ++failed;
                bts_navigation_path_destroy(result);
            }
        });
    for (auto& thread : threads)
        thread.join();
    check(failed == 0, "concurrent callback queries");
    BtsNavigationEngineCreateInfo engineSettings = BTS_NAVIGATION_ENGINE_CREATE_INFO_INIT;
    BtsNavigationEngine* engine{};
    check(bts_navigation_engine_create(&engineSettings, &engine) == BTS_NAVIGATION_SUCCESS,
          "engine");
    BtsNavigationEngineRegionInfo region = BTS_NAVIGATION_ENGINE_REGION_INFO_INIT;
    check(bts_navigation_engine_add_provider(engine, provider, &region) == BTS_NAVIGATION_SUCCESS,
          "register");
    bts_navigation_provider_destroy(provider);
    check(host.released == 0, "engine retains provider");
    bts_navigation_engine_destroy(engine);
    check(host.released == 1, "last owner releases callback");
    descriptor.plan = query;
    settings.release = nullptr;
    provider = nullptr;
    check(bts_navigation_provider_create(&settings, &provider) == BTS_NAVIGATION_INVALID_ARGUMENT
              && !provider,
          "reject unpaired owner");
    settings.release = release;
    descriptor.query_capabilities.native_algorithms = 1;
    descriptor.query_capabilities.adapted_algorithms = 1;
    check(bts_navigation_provider_create(&settings, &provider) == BTS_NAVIGATION_INVALID_ARGUMENT
              && !provider,
          "reject conflicting capabilities");
    check(host.retained == host.released, "rollback releases retention");
}
} // namespace
int main() {
    try {
        run();
        std::cout << "provider host contracts passed\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
