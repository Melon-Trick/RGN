#include <beyond_the_stars/ffi/abi/native_api_internal.h>
#include <beyond_the_stars/ffi/framework/ownership/retained_host_callback.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_query_observer.h>

namespace {
class HostQueryObserver final
    : public beyond_the_stars::NavigationQueryObserver,
      private beyond_the_stars::ffi_detail::RetainedHostCallback<BtsQueryObserverSettings> {
public:
    explicit HostQueryObserver(BtsQueryObserverSettings settings)
        : RetainedHostCallback(settings) {}
    void expanded(beyond_the_stars::VolumeId volume,
                  beyond_the_stars::Int3 coordinate,
                  float cost) noexcept override {
        settings_.expanded(
            settings_.user_data, volume, {coordinate.x, coordinate.y, coordinate.z}, cost);
    }
};
} // namespace
extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_query_observer_create(
    const BtsQueryObserverSettings* settings, BtsNavigationQueryObserver** output) {
    using namespace beyond_the_stars::ffi_detail;
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null observer output");
    *output = nullptr;
    if (!validStructure(settings, sizeof(BtsQueryObserverSettings)) || !settings->expanded
        || !validCallbackOwnership(*settings))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                    "invalid query observer callbacks or ownership");
    return protect([&]() -> BtsNavigationStatus {
        auto observer = std::make_unique<BtsNavigationQueryObserver>();
        observer->value = std::make_shared<HostQueryObserver>(*settings);
        *output = observer.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_navigation_query_observer_destroy(BtsNavigationQueryObserver* observer) {
    delete observer;
}
}
