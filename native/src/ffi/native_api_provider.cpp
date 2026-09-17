#include <beyond_the_stars/engine/plugins/plugin_navigation_provider.h>
#include <beyond_the_stars/ffi/native_api_engine_shared.h>
#include <beyond_the_stars/ffi/native_api_internal.h>
#include <beyond_the_stars/ffi/retained_host_callback.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/plugin_api.h>

struct BtsNavigationProvider {
    std::shared_ptr<const beyond_the_stars::INavigationProvider> value;
};
using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;
extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_provider_create(
    const BtsNavigationProviderSettings* settings, BtsNavigationProvider** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null provider output");
    *output = nullptr;
    if (!validStructure(settings, sizeof(*settings)) || !settings->descriptor
        || !validCallbackOwnership(*settings)
        || !validStructure(settings->descriptor,
                           offsetof(BtsPluginProviderDescriptor, query_capabilities))
        || (settings->descriptor->user_data && !settings->retain))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid provider settings or ownership");
    return protect([&]() -> BtsNavigationStatus {
        auto lifetime =
            std::make_shared<RetainedHostCallback<BtsNavigationProviderSettings>>(*settings);
        auto value = plugin_detail::makeProvider(*settings->descriptor, std::move(lifetime));
        if (!value)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid provider descriptor");
        *output = new BtsNavigationProvider{std::move(value)};
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_navigation_provider_destroy(BtsNavigationProvider* provider) {
    delete provider;
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_provider_find_path(const BtsNavigationProvider* provider,
                                  const BtsNavigationPathQuery* query,
                                  BtsNavigationPath** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null path output");
    *output = nullptr;
    if (!provider || !provider->value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null provider");
    return protect([&]() -> BtsNavigationStatus {
        const auto options = convertQuery(query);
        if (!options)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid provider query");
        // Retain across reentrant host code, including destruction of the originating handle.
        const auto owner = provider->value;
        return createPath(owner->findPath(convert(query->start), convert(query->goal), *options),
                          output);
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_add_provider(BtsNavigationEngine* engine,
                                   const BtsNavigationProvider* provider,
                                   BtsNavigationEngineRegionInfo* output) {
    if (!engine || !engine->value || !provider || !provider->value
        || !validStructure(output, engineRegionInfoSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid provider registration");
    return protect([&]() -> BtsNavigationStatus {
        const auto result = engine->value->registerProvider(provider->value);
        const auto status = convertEngineStatus(result.status);
        if (status != BTS_NAVIGATION_SUCCESS)
            return fail(status, result.message);
        output->handle = convertHandle(result.region);
        output->domain = result.domain.value();
        output->bounds = {convert(result.bounds.min), convert(result.bounds.max)};
        return BTS_NAVIGATION_SUCCESS;
    });
}
}
