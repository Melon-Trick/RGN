#pragma once
#include <rgn/motion/control/cbs/difference_bounds/zero_diagonal_view.h>
#include <rgn/motion/control/cbs/difference_bounds/bounds_contract.h>

#include <limits>
namespace rgn::coordination_detail {
using ReservationZeroDiagonalDifferenceBoundsView =
    ReservationZeroDiagonalDifferenceBoundsStorageView<ReservationDifferenceBound>;
struct ReservationZeroDiagonalDifferenceBoundsLayout {
    using Storage = ReservationDifferenceBound;
    bool supports(std::size_t maximum) const {
        return maximum <= static_cast<std::size_t>(std::numeric_limits<Storage>::max());
    }
    std::optional<std::size_t> extent(std::size_t count) const {
        if (count > 1 && count > std::numeric_limits<std::size_t>::max() / (count - 1))
            return std::nullopt;
        return count ? count * (count - 1) : 0;
    }
    auto view(std::span<ReservationDifferenceBound> values, std::size_t count) const {
        return ReservationZeroDiagonalDifferenceBoundsView(values, count);
    }
    auto readView(std::span<const ReservationDifferenceBound> values, std::size_t count) const {
        return ReservationZeroDiagonalDifferenceBoundsStorageView<const ReservationDifferenceBound>(
            values, count);
    }
};
static_assert(
    ReservationDifferenceBoundsReadableLayout<ReservationZeroDiagonalDifferenceBoundsLayout>);
} // namespace rgn::coordination_detail
