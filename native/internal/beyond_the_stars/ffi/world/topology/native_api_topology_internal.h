#pragma once
#include <beyond_the_stars/ffi/framework/ownership/owned_operation.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/navigation_topology.h>
#include <beyond_the_stars/world/topology/navigation_connectivity_graph.h>

#include <algorithm>
#include <cstddef>
#include <memory>
#include <string_view>
#include <utility>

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
