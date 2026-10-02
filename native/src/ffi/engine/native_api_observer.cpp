#include <rgn/ffi/framework/ownership/retained_host_callback.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/queries/policy_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_query_observer.h>

#include <cstddef>
#include <memory>
#include <string_view>

namespace {
class HostQueryObserver final
    : public rgn::NavigationQueryObserver,
      private rgn::ffi_detail::RetainedHostCallback<RgnQueryObserverSettings> {
public:
    explicit HostQueryObserver(RgnQueryObserverSettings settings)
        : RetainedHostCallback(settings) {}
    void expanded(rgn::VolumeId volume, rgn::Int3 coordinate, float cost) noexcept override {
        settings_.expanded(
            settings_.user_data, volume, {coordinate.x, coordinate.y, coordinate.z}, cost);
    }
};
} // namespace
extern "C" {
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_query_observer_create(
    const RgnQueryObserverSettings* settings, RgnNavigationQueryObserver** output) {
    using namespace rgn::ffi_detail;
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null observer output");
    *output = nullptr;
    if (!validStructure(settings, sizeof(RgnQueryObserverSettings)) || !settings->expanded
        || !validCallbackOwnership(*settings))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT,
                    "invalid query observer callbacks or ownership");
    return protect([&]() -> RgnNavigationStatus {
        auto observer = std::make_unique<RgnNavigationQueryObserver>();
        observer->value = std::make_shared<HostQueryObserver>(*settings);
        *output = observer.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}
void RGN_NATIVE_CALL rgn_navigation_query_observer_destroy(RgnNavigationQueryObserver* observer) {
    delete observer;
}
}
