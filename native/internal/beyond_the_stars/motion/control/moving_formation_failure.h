#pragma once
#include <beyond_the_stars/motion/control/navigation_moving_formation.h>
#include <beyond_the_stars/planning/core/query_failure.h>

#include <new>
#include <stdexcept>

namespace beyond_the_stars::moving_formation_detail {
/// Shared admission/execution failure policy. Call only while handling an exception.
/// Query failures preserve the reason already set by the work that rejected the request.
inline void classifyCurrentFailure(PathStatus& status,
                                   NavigationMovingFormationFailure& reason) noexcept {
    try {
        throw;
    } catch (const query_detail::QueryFailure& failure) {
        status = failure.status;
    } catch (const std::bad_alloc&) {
        status = PathStatus::budgetExceeded;
        reason = NavigationMovingFormationFailure::interrupted;
    } catch (const std::length_error&) {
        status = PathStatus::budgetExceeded;
        reason = NavigationMovingFormationFailure::interrupted;
    } catch (...) {
        status = PathStatus::invalidRequest;
        reason = NavigationMovingFormationFailure::invalidInput;
    }
}
} // namespace beyond_the_stars::moving_formation_detail
