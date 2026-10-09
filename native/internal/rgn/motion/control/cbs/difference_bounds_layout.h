#pragma once
#include <rgn/motion/control/cbs/difference_bounds/bounded_int16.h>
#include <rgn/motion/control/cbs/difference_bounds/bounded_int8.h>
namespace rgn::coordination_detail {
using CbsDefaultDifferenceBoundsLayout = ReservationZeroDiagonalDifferenceBoundsLayout;
// Query-local composition only: dispatch once from the admitted cap, never
// from fixture identities, current values, route ordering or resource quotas.
template <class Run>
auto withCbsDifferenceBoundsLayout(std::size_t maximum, const Run& run) {
    const ReservationBoundedInt8DifferenceBoundsLayout byte;
    if (byte.supports(maximum))
        return run(byte);
    const ReservationBoundedInt16DifferenceBoundsLayout compact;
    if (compact.supports(maximum))
        return run(compact);
    return run(CbsDefaultDifferenceBoundsLayout{});
}
} // namespace rgn::coordination_detail
