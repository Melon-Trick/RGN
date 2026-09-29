#pragma once
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/native_api.h>

#include <algorithm>
#include <cstddef>
#include <string_view>
#include <utility>

#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    #include <beyond_the_stars/motion/avoidance/context_steering.h>
    #include <beyond_the_stars/motion/avoidance/local_avoidance.h>

    #include <variant>
#endif

struct BtsAvoidanceSystem {
#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    std::variant<beyond_the_stars::LocalAvoidanceSystem, beyond_the_stars::ContextSteeringSystem>
        value;
    template <class T>
    explicit BtsAvoidanceSystem(T settings) : value(std::move(settings)) {}
#endif
};
namespace beyond_the_stars::ffi_detail {
/// One shared ownership validation and exception boundary for solver transports.
template <class System, class F>
BtsNavigationStatus avoidanceAccess(System* system, F&& operation) {
    if (!system)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "missing avoidance system");
#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    return protect([&] { return std::visit(std::forward<F>(operation), system->value); });
#else
    (void)operation;
    return fail(BTS_NAVIGATION_NOT_SUPPORTED, "avoidance module disabled");
#endif
}
} // namespace beyond_the_stars::ffi_detail
