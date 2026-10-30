#pragma once
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/native_api.h>

#include <algorithm>
#include <cstddef>
#include <string_view>
#include <utility>

#if defined(RGN_HAS_AVOIDANCE)
    #include <rgn/motion/avoidance/context_steering.h>
    #include <rgn/motion/avoidance/local_avoidance.h>

    #include <variant>
#endif

struct RgnAvoidanceSystem {
#if defined(RGN_HAS_AVOIDANCE)
    std::variant<rgn::LocalAvoidanceSystem, rgn::ContextSteeringSystem> value;
    template <class T>
    explicit RgnAvoidanceSystem(T settings) : value(std::move(settings)) {}
#endif
};
namespace rgn::ffi_detail {
/// One shared ownership validation and exception boundary for solver transports.
template <class System, class F>
RgnNavigationStatus avoidanceAccess(System* system, F&& operation) {
    if (!system)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "missing avoidance system");
#if defined(RGN_HAS_AVOIDANCE)
    return protect([&] { return std::visit(std::forward<F>(operation), system->value); });
#else
    (void)operation;
    return fail(RGN_NAVIGATION_NOT_SUPPORTED, "avoidance module disabled");
#endif
}
} // namespace rgn::ffi_detail
