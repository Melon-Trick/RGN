#include <rgn/ffi/abi/structure_sizes.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/native_api.h>
#include <rgn/planning/incremental/navigation_compute_backend.h>

#include <algorithm>
#include <array>
#include <cstring>
#include <new>
#include <string_view>

namespace rgn::ffi_detail {
namespace {

struct LastError {
    RgnNavigationStatus status{RGN_NAVIGATION_SUCCESS};
    std::array<char, 256> message{};
};

thread_local LastError lastError;

} // namespace

RgnNavigationStatus fail(RgnNavigationStatus status, std::string_view message) noexcept {
    lastError.status = status;
    lastError.message.fill('\0');
    const std::size_t count = std::min(message.size(), lastError.message.size() - 1);
    std::memcpy(lastError.message.data(), message.data(), count);
    return status;
}

RgnNavigationStatus copyLastError(RgnErrorInfo* error) noexcept {
    if (!validStructure(error, errorInfoSize))
        return RGN_NAVIGATION_INVALID_ARGUMENT;
    error->status = lastError.status;
    std::memcpy(error->message, lastError.message.data(), lastError.message.size());
    return RGN_NAVIGATION_SUCCESS;
}

RgnNavigationStatus translateCurrentException() noexcept {
    try {
        throw;
    } catch (const std::bad_alloc&) {
        return fail(RGN_NAVIGATION_OUT_OF_MEMORY, "allocation failed");
    } catch (const NavigationComputeNotSupported& error) {
        return fail(RGN_NAVIGATION_NOT_SUPPORTED, error.what());
    } catch (...) {
        return fail(RGN_NAVIGATION_INTERNAL_ERROR, "unexpected native exception");
    }
}
} // namespace rgn::ffi_detail
