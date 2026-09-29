#include <beyond_the_stars/ffi/abi/structure_sizes.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/planning/incremental/navigation_compute_backend.h>

#include <algorithm>
#include <array>
#include <cstring>
#include <new>
#include <string_view>

namespace beyond_the_stars::ffi_detail {
namespace {

struct LastError {
    BtsNavigationStatus status{BTS_NAVIGATION_SUCCESS};
    std::array<char, 256> message{};
};

thread_local LastError lastError;

} // namespace

BtsNavigationStatus fail(BtsNavigationStatus status, std::string_view message) noexcept {
    lastError.status = status;
    lastError.message.fill('\0');
    const std::size_t count = std::min(message.size(), lastError.message.size() - 1);
    std::memcpy(lastError.message.data(), message.data(), count);
    return status;
}

BtsNavigationStatus copyLastError(BtsErrorInfo* error) noexcept {
    if (!validStructure(error, errorInfoSize))
        return BTS_NAVIGATION_INVALID_ARGUMENT;
    error->status = lastError.status;
    std::memcpy(error->message, lastError.message.data(), lastError.message.size());
    return BTS_NAVIGATION_SUCCESS;
}

BtsNavigationStatus translateCurrentException() noexcept {
    try {
        throw;
    } catch (const std::bad_alloc&) {
        return fail(BTS_NAVIGATION_OUT_OF_MEMORY, "allocation failed");
    } catch (const NavigationComputeNotSupported& error) {
        return fail(BTS_NAVIGATION_NOT_SUPPORTED, error.what());
    } catch (...) {
        return fail(BTS_NAVIGATION_INTERNAL_ERROR, "unexpected native exception");
    }
}
} // namespace beyond_the_stars::ffi_detail
