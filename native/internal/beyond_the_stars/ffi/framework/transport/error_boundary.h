#pragma once
#include <beyond_the_stars/native_api.h>

#include <string_view>
#include <utility>

namespace beyond_the_stars::ffi_detail {
[[nodiscard]] BtsNavigationStatus fail(BtsNavigationStatus status,
                                       std::string_view message) noexcept;
[[nodiscard]] BtsNavigationStatus copyLastError(BtsErrorInfo* error) noexcept;

/// Called only inside a catch handler. The implementation owns native exception mapping;
/// transport templates do not depend on engine or algorithm exception definitions.
[[nodiscard]] BtsNavigationStatus translateCurrentException() noexcept;

template <typename Callable>
BtsNavigationStatus protect(Callable&& callable) noexcept {
    try {
        return std::forward<Callable>(callable)();
    } catch (...) {
        return translateCurrentException();
    }
}
} // namespace beyond_the_stars::ffi_detail
