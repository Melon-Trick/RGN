#pragma once
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <exception>

namespace beyond_the_stars::query_detail {
/// Internal unwinding of bounded searches; public boundaries retain the PathStatus.
struct QueryFailure final : std::exception {
    explicit QueryFailure(PathStatus value) : status(value) {}
    PathStatus status;
};
} // namespace beyond_the_stars::query_detail
