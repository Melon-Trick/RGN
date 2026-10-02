#pragma once
#include <rgn/native_api.h>

#include <string_view>
#include <utility>

namespace rgn::ffi_detail {
[[nodiscard]] RgnNavigationStatus fail(RgnNavigationStatus status,
                                       std::string_view message) noexcept;
[[nodiscard]] RgnNavigationStatus copyLastError(RgnErrorInfo* error) noexcept;

/// Called only inside a catch handler. The implementation owns native exception mapping;
/// transport templates do not depend on engine or algorithm exception definitions.
[[nodiscard]] RgnNavigationStatus translateCurrentException() noexcept;

template <typename Callable>
RgnNavigationStatus protect(Callable&& callable) noexcept {
    try {
        return std::forward<Callable>(callable)();
    } catch (...) {
        return translateCurrentException();
    }
}
} // namespace rgn::ffi_detail
