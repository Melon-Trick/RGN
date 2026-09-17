#pragma once
#include <beyond_the_stars/ffi/native_api_internal.h>
namespace beyond_the_stars::ffi_detail {
template <class Registry>
BtsNavigationStatus createRegistry(Registry** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null registry output");
    *output = nullptr;
    return protect([&]() -> BtsNavigationStatus {
        *output = new Registry();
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
