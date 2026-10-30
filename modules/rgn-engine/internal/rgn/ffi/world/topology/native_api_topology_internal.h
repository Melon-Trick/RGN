#pragma once
#include <rgn/ffi/framework/ownership/owned_operation.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_topology.h>
#include <rgn/world/topology/navigation_connectivity_graph.h>

#include <algorithm>
#include <cstddef>
#include <memory>
#include <string_view>
#include <utility>

struct RgnNavigationConnectivityGraph {
    std::shared_ptr<rgn::ffi_detail::RetainedValue<rgn::NavigationConnectivityGraph>> value;
};

struct RgnNavigationCoarseRoute {
    rgn::NavigationRoute value;
};
namespace rgn::ffi_detail {
template <class Operation>
RgnNavigationStatus routeResult(RgnNavigationCoarseRoute** out, Operation operation) {
    if (!out)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null route output");
    *out = nullptr;
    return protect([&]() -> RgnNavigationStatus {
        auto value = operation();
        if (!value.valid())
            return fail(RGN_NAVIGATION_NO_PATH, "no coarse route");
        auto result = std::make_unique<RgnNavigationCoarseRoute>();
        result->value = std::move(value);
        *out = result.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}
inline bool endpoints(const RgnVec3* start, const RgnVec3* goal) {
    return start && goal && convert(*start).finite() && convert(*goal).finite();
}
} // namespace rgn::ffi_detail
