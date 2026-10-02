#pragma once
#include <rgn/engine/scheduling/navigation_query_scheduler.h>
#include <rgn/native_api.h>

namespace rgn::ffi_detail {
[[nodiscard]] RgnNavigationQueryState convertQueryState(NavigationQueryState state) noexcept;
} // namespace rgn::ffi_detail
