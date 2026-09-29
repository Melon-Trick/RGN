#pragma once
#include <beyond_the_stars/ffi/abi/native_api_internal.h>
#include <beyond_the_stars/navigation/foundation/navigation_topology.h>

namespace beyond_the_stars::ffi_detail {
/// Common portal prefix used by standalone topology and path traversal descriptors.
template <class Input>
NavigationPortal nativePortal(const Input& in) {
    return {in.from, in.to, convert(in.exit), convert(in.entry), in.traversal_cost, in.user_data};
}
template <class Output>
Output hostPortal(const NavigationPortal& in) {
    Output result{};
    result.from = in.from;
    result.to = in.to;
    result.exit = convert(in.exit);
    result.entry = convert(in.entry);
    result.traversal_cost = in.traversalCost;
    result.user_data = in.userData;
    return result;
}
} // namespace beyond_the_stars::ffi_detail
