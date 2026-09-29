#pragma once
#include <beyond_the_stars/ffi/abi/native_api_internal.h>
#include <beyond_the_stars/ffi/framework/ownership/owned_operation.h>
#include <beyond_the_stars/navigation/foundation/navigation_topology.h>
#include <beyond_the_stars/world/topology/navigation_connectivity_graph.h>

struct BtsNavigationConnectivityGraph {
    std::shared_ptr<
        beyond_the_stars::ffi_detail::RetainedValue<beyond_the_stars::NavigationConnectivityGraph>>
        value;
};

struct BtsNavigationCoarseRoute {
    beyond_the_stars::NavigationRoute value;
};
namespace beyond_the_stars::ffi_detail {
template <class Operation>
BtsNavigationStatus routeResult(BtsNavigationCoarseRoute** out, Operation operation) {
    if (!out)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null route output");
    *out = nullptr;
    return protect([&]() -> BtsNavigationStatus {
        auto value = operation();
        if (!value.valid())
            return fail(BTS_NAVIGATION_NO_PATH, "no coarse route");
        auto result = std::make_unique<BtsNavigationCoarseRoute>();
        result->value = std::move(value);
        *out = result.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}
inline bool endpoints(const BtsVec3* start, const BtsVec3* goal) {
    return start && goal && convert(*start).finite() && convert(*goal).finite();
}
} // namespace beyond_the_stars::ffi_detail
