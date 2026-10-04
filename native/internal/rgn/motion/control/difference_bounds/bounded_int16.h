#pragma once
#include <rgn/motion/control/difference_bounds/zero_diagonal.h>
namespace rgn::coordination_detail {
// A lossless adapter only for certified tick caps <= INT16_MAX; wider domains
// select the full int64 layout before the common search begins.
struct ReservationBoundedInt16DifferenceBoundsLayout {
    using Storage = std::int16_t;
    bool supports(std::size_t maximum) const {
        return maximum <= static_cast<std::size_t>(std::numeric_limits<Storage>::max());
    }
    std::optional<std::size_t> extent(std::size_t count) const {
        return ReservationZeroDiagonalDifferenceBoundsLayout{}.extent(count);
    }
    auto view(std::span<Storage> values, std::size_t count) const {
        return ReservationZeroDiagonalDifferenceBoundsStorageView<Storage>(values, count);
    }
    auto readView(std::span<const Storage> values, std::size_t count) const {
        return ReservationZeroDiagonalDifferenceBoundsStorageView<const Storage>(values, count);
    }
};
static_assert(
    ReservationDifferenceBoundsReadableLayout<ReservationBoundedInt16DifferenceBoundsLayout>);
} // namespace rgn::coordination_detail
