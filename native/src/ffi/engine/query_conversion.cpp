#include <beyond_the_stars/engine/scheduling/navigation_query_scheduler.h>
#include <beyond_the_stars/ffi/engine/query_conversion.h>
#include <beyond_the_stars/native_api.h>

#include <cstddef>
#include <cstring>

namespace beyond_the_stars::ffi_detail {
BtsNavigationQueryState convertQueryState(NavigationQueryState state) noexcept {
    switch (state) {
        case NavigationQueryState::rejected:
            return BTS_NAVIGATION_QUERY_REJECTED;
        case NavigationQueryState::queued:
            return BTS_NAVIGATION_QUERY_QUEUED;
        case NavigationQueryState::running:
            return BTS_NAVIGATION_QUERY_RUNNING;
        case NavigationQueryState::succeeded:
            return BTS_NAVIGATION_QUERY_SUCCEEDED;
        case NavigationQueryState::failed:
            return BTS_NAVIGATION_QUERY_FAILED;
        case NavigationQueryState::cancelled:
            return BTS_NAVIGATION_QUERY_CANCELLED;
        case NavigationQueryState::timedOut:
            return BTS_NAVIGATION_QUERY_TIMED_OUT;
    }
    return BTS_NAVIGATION_QUERY_REJECTED;
}
} // namespace beyond_the_stars::ffi_detail
