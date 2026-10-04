#pragma once
#include <concepts>
namespace rgn::coordination_detail {
// Synchronous reduction of an already overlapping chronological index range.
// [begin,end] is the nonempty common time window, seconds. The returned value
// must cover every segment with positive temporal overlap; discarded children
// are certified disjoint by endpoint times. Only descend to existing children;
// no changed geometry, point order, PMR, identity or retained callback. Each
// descent is admitted before changing the local range, exceptions propagate.
// Leaf/wait ranges remain unchanged. The consumer rechecks any smaller pair
// through the same charged exact kernel; reduction never proves contact.
template <class Range, class Endpoint, class Expand>
concept ReservationContactRangePorts =
    requires(Range range, const Endpoint& endpoint, const Expand& expand) {
        { range.leaf() } -> std::same_as<bool>;
        { range.left() } -> std::same_as<Range>;
        { range.right() } -> std::same_as<Range>;
        { endpoint(range, true) } -> std::same_as<double>;
        { expand() } -> std::same_as<void>;
    };
template <class Reducer, class Range, class Endpoint, class Expand>
concept ReservationContactRangeReduction = ReservationContactRangePorts<Range, Endpoint, Expand>
                                           && requires(const Reducer& reducer,
                                                       Range range,
                                                       double begin,
                                                       double end,
                                                       const Endpoint& endpoint,
                                                       const Expand& expand) {
                                                  {
                                                      reducer(range, begin, end, endpoint, expand)
                                                  } -> std::same_as<Range>;
                                              };
} // namespace rgn::coordination_detail
