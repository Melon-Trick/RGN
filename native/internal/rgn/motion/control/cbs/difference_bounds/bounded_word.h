#pragma once
#include <rgn/motion/control/cbs/difference_bounds/zero_diagonal.h>
namespace rgn::coordination_detail {
// Immutable signed-word capability admitted from the entire tick cap before
// allocation. Both facets use the same off-diagonal indexing and int64 kernel.
// Every stored value belongs to [-maximum,maximum]; narrower arithmetic is
// never used. The word owns no storage, callbacks, work credits or allocator.
template <std::signed_integral Word>
    requires(sizeof(Word) <= sizeof(ReservationDifferenceBound))
struct ReservationBoundedDifferenceBoundsWord {
    using Storage = Word;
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
} // namespace rgn::coordination_detail
