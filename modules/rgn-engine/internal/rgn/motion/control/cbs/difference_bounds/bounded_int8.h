#pragma once
#include <rgn/motion/control/cbs/difference_bounds/bounded_word.h>
namespace rgn::coordination_detail {
using ReservationBoundedInt8DifferenceBoundsLayout =
    ReservationBoundedDifferenceBoundsWord<std::int8_t>;
static_assert(
    ReservationDifferenceBoundsReadableLayout<ReservationBoundedInt8DifferenceBoundsLayout>);
} // namespace rgn::coordination_detail
