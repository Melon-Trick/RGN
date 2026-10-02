#include <rgn/ffi/abi/budget_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/framework/execution/native_api_execution_control.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/native_api.h>
#include <rgn/planning/core/query_options.h>

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <memory>
#include <optional>
#include <string_view>
using namespace rgn;
namespace rgn::ffi_detail {
std::optional<QueryControl> executionControl(const RgnExecutionControl* source) {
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
} // namespace rgn::ffi_detail
extern "C" {
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_cancellation_create(RgnCancellationToken** output) {
    if (!output)
        return ffi_detail::fail(RGN_NAVIGATION_INVALID_ARGUMENT, "missing cancellation output");
    *output = nullptr;
    return ffi_detail::protect([&]() -> RgnNavigationStatus {
        auto result = std::make_unique<RgnCancellationToken>();
        result->value = std::make_shared<std::atomic_bool>(false);
        *output = result.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_cancellation_cancel(RgnCancellationToken* value) {
    if (!value || !value->value)
        return ffi_detail::fail(RGN_NAVIGATION_INVALID_ARGUMENT, "missing cancellation token");
    value->value->store(true, std::memory_order_relaxed);
    return RGN_NAVIGATION_SUCCESS;
}
void RGN_NATIVE_CALL rgn_navigation_cancellation_destroy(RgnCancellationToken* value) {
    delete value;
}
}
