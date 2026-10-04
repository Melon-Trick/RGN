#pragma once
#include <rgn/planning/coordination/reservation_contact_range_contract.h>
namespace rgn::coordination_detail {
struct ReservationFullContactRange {
    template <class Range, class Endpoint, class Expand>
        requires ReservationContactRangePorts<Range, Endpoint, Expand>
    Range operator()(Range range, double, double, const Endpoint&, const Expand&) const {
        return range;
    }
};
} // namespace rgn::coordination_detail
