#pragma once
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/native_api.h>

#include <cstddef>
#include <string_view>
#include <utility>
namespace rgn::ffi_detail {
template <class Registry, class... Args>
RgnNavigationStatus createRegistry(Registry** output, Args&&... args) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null registry output");
    *output = nullptr;
    return protect([&]() -> RgnNavigationStatus {
        *output = new Registry(std::forward<Args>(args)...);
        return RGN_NAVIGATION_SUCCESS;
    });
}
template <class Registry>
RgnNavigationStatus clearRegistry(Registry* registry) {
    if (!registry)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null registry");
    return protect([&]() -> RgnNavigationStatus {
        registry->value.clear();
        return RGN_NAVIGATION_SUCCESS;
    });
}
} // namespace rgn::ffi_detail
