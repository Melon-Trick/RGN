#include <beyond_the_stars/ffi/abi/budget_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/framework/execution/native_api_execution_control.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/planning/core/query_options.h>

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <memory>
#include <optional>
#include <string_view>
using namespace beyond_the_stars;
namespace beyond_the_stars::ffi_detail {
std::optional<QueryControl> executionControl(const BtsExecutionControl* source) {
    QueryControl result;
    if (!source)
        return result;
    if (!validStructure(source, sizeof(*source)) || !std::isfinite(source->maximum_seconds)
        || source->maximum_seconds < 0 || (source->memory_budget && !source->memory_budget->value)
        || (source->cancellation && !source->cancellation->value))
        return std::nullopt;
    if (source->memory_budget)
        result.memoryBudget = source->memory_budget->value;
    if (source->cancellation)
        result.cancellationFlag = source->cancellation->value;
    if (source->maximum_seconds > 0) {
        const auto now = std::chrono::steady_clock::now();
        const auto available =
            std::chrono::duration<double>(std::chrono::steady_clock::time_point::max() - now)
                .count();
        if (source->maximum_seconds >= available)
            return std::nullopt;
        result.deadline = now
                          + std::chrono::duration_cast<std::chrono::steady_clock::duration>(
                              std::chrono::duration<double>(source->maximum_seconds));
    }
    return result;
}
} // namespace beyond_the_stars::ffi_detail
extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_cancellation_create(BtsCancellationToken** output) {
    if (!output)
        return ffi_detail::fail(BTS_NAVIGATION_INVALID_ARGUMENT, "missing cancellation output");
    *output = nullptr;
    return ffi_detail::protect([&]() -> BtsNavigationStatus {
        auto result = std::make_unique<BtsCancellationToken>();
        result->value = std::make_shared<std::atomic_bool>(false);
        *output = result.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_cancellation_cancel(BtsCancellationToken* value) {
    if (!value || !value->value)
        return ffi_detail::fail(BTS_NAVIGATION_INVALID_ARGUMENT, "missing cancellation token");
    value->value->store(true, std::memory_order_relaxed);
    return BTS_NAVIGATION_SUCCESS;
}
void BTS_NATIVE_CALL bts_navigation_cancellation_destroy(BtsCancellationToken* value) {
    delete value;
}
}
