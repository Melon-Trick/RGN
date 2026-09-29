#pragma once

#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/native_api.h>

#include <atomic>
#include <utility>

namespace beyond_the_stars::ffi_detail {
/// Shared FFI ownership/admission for mutable objects invoking synchronous host callbacks.
template <class Native>
struct RetainedValue {
    Native value;
    std::atomic_flag busy = ATOMIC_FLAG_INIT;
    template <class... Arguments>
    explicit RetainedValue(Arguments&&... arguments)
        : value(std::forward<Arguments>(arguments)...) {}
};
template <class Handle, class Operation>
BtsNavigationStatus ownedOperation(const Handle* handle, Operation operation) {
    if (!handle || !handle->value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid retained object");
    const auto owner = handle->value;
    if (owner->busy.test_and_set(std::memory_order_acquire))
        return fail(BTS_NAVIGATION_NOT_READY, "native operation already active");
    // protect is noexcept, so every callback/allocation failure releases admission here.
    const auto status = protect([&] { return operation(owner->value); });
    owner->busy.clear(std::memory_order_release);
    return status;
}
} // namespace beyond_the_stars::ffi_detail
