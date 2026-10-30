#pragma once
#include <rgn/planning/core/navigation_pathing_types.h>

#include <exception>

namespace rgn::query_detail {
/// Internal unwinding of bounded searches; public boundaries retain the PathStatus.
struct QueryFailure final : std::exception {
    explicit QueryFailure(PathStatus value) : status(value) {}
    PathStatus status;
};
} // namespace rgn::query_detail
