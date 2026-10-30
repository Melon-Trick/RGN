#pragma once
#include <rgn/planning/coordination/reservation_contact_range_contract.h>
namespace rgn::coordination_detail {
struct ReservationOverlapContactRange {
    template <class Range, class Endpoint, class Expand>
        requires ReservationContactRangePorts<Range, Endpoint, Expand>
    Range operator()(Range range,
                     double begin,
                     double end,
                     const Endpoint& endpoint,
                     const Expand& expand) const {
        while (!range.leaf()) {
            const auto left = range.left(), right = range.right();
            if (endpoint(left, true) <= begin) {
                expand();
                range = right;
            } else if (endpoint(right, false) >= end) {
                expand();
                range = left;
            } else
                break;
        }
        return range;
    }
};
} // namespace rgn::coordination_detail
