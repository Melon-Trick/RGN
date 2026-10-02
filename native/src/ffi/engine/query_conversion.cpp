#include <rgn/engine/scheduling/navigation_query_scheduler.h>
#include <rgn/ffi/engine/query_conversion.h>
#include <rgn/native_api.h>

#include <cstddef>
#include <cstring>

namespace rgn::ffi_detail {
RgnNavigationQueryState convertQueryState(NavigationQueryState state) noexcept {
    switch (state) {
        case NavigationQueryState::rejected:
            return RGN_NAVIGATION_QUERY_REJECTED;
        case NavigationQueryState::queued:
            return RGN_NAVIGATION_QUERY_QUEUED;
        case NavigationQueryState::running:
            return RGN_NAVIGATION_QUERY_RUNNING;
        case NavigationQueryState::succeeded:
            return RGN_NAVIGATION_QUERY_SUCCEEDED;
        case NavigationQueryState::failed:
            return RGN_NAVIGATION_QUERY_FAILED;
        case NavigationQueryState::cancelled:
            return RGN_NAVIGATION_QUERY_CANCELLED;
        case NavigationQueryState::timedOut:
            return RGN_NAVIGATION_QUERY_TIMED_OUT;
    }
    return RGN_NAVIGATION_QUERY_REJECTED;
}
} // namespace rgn::ffi_detail
