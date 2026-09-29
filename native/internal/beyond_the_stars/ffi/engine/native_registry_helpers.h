#pragma once
#include <beyond_the_stars/ffi/abi/native_api_internal.h>

#include <utility>
namespace beyond_the_stars::ffi_detail {
template <class Registry, class... Args>
BtsNavigationStatus createRegistry(Registry** output, Args&&... args) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null registry output");
    *output = nullptr;
    return protect([&]() -> BtsNavigationStatus {
        *output = new Registry(std::forward<Args>(args)...);
        return BTS_NAVIGATION_SUCCESS;
    });
}
template <class Registry>
BtsNavigationStatus clearRegistry(Registry* registry) {
    if (!registry)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null registry");
    return protect([&]() -> BtsNavigationStatus {
        registry->value.clear();
        return BTS_NAVIGATION_SUCCESS;
    });
}
} // namespace beyond_the_stars::ffi_detail
