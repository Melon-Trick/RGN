#pragma once
#include <beyond_the_stars/engine/scheduling/navigation_query_scheduler.h>
#include <beyond_the_stars/native_api.h>

namespace beyond_the_stars::ffi_detail {
[[nodiscard]] BtsNavigationQueryState convertQueryState(NavigationQueryState state) noexcept;
} // namespace beyond_the_stars::ffi_detail
