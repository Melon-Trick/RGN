#pragma once
#include <rgn/motion/control/cbs/difference_bounds/bounded_word.h>
namespace rgn::coordination_detail {
using ReservationBoundedInt16DifferenceBoundsLayout =
    ReservationBoundedDifferenceBoundsWord<std::int16_t>;
static_assert(
    ReservationDifferenceBoundsReadableLayout<ReservationBoundedInt16DifferenceBoundsLayout>);
} // namespace rgn::coordination_detail
