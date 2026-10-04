#pragma once
#include <rgn/motion/control/reservation_difference_bounds_contract.h>

#include <limits>
#include <type_traits>
namespace rgn::coordination_detail {
template <class Value>
    requires std::signed_integral<std::remove_const_t<Value>>
class ReservationDenseDifferenceBoundsStorageView {
    std::span<Value> values_;
    std::size_t count_;

public:
    using Storage = std::remove_const_t<Value>;
    ReservationDenseDifferenceBoundsStorageView(std::span<Value> values, std::size_t count)
        : values_(values), count_(count) {}
    ReservationDifferenceBound get(std::size_t from, std::size_t to) const {
        return values_[from * count_ + to];
    }
    void set(std::size_t from, std::size_t to, ReservationDifferenceBound value) const
        requires(!std::is_const_v<Value>)
    {
        values_[from * count_ + to] = value;
    }
    std::span<const ReservationDifferenceBound> values() const {
        return values_;
    }
};
using ReservationDenseDifferenceBoundsView =
    ReservationDenseDifferenceBoundsStorageView<ReservationDifferenceBound>;
struct ReservationDenseDifferenceBoundsLayout {
    using Storage = ReservationDifferenceBound;
    bool supports(std::size_t maximum) const {
        return maximum <= static_cast<std::size_t>(std::numeric_limits<Storage>::max());
    }
    std::optional<std::size_t> extent(std::size_t count) const {
        if (count && count > std::numeric_limits<std::size_t>::max() / count)
            return std::nullopt;
        return count * count;
    }
    auto view(std::span<ReservationDifferenceBound> values, std::size_t count) const {
        return ReservationDenseDifferenceBoundsView(values, count);
    }
    auto readView(std::span<const ReservationDifferenceBound> values, std::size_t count) const {
        return ReservationDenseDifferenceBoundsStorageView<const ReservationDifferenceBound>(values,
                                                                                             count);
    }
};
static_assert(ReservationDifferenceBoundsReadableLayout<ReservationDenseDifferenceBoundsLayout>);
} // namespace rgn::coordination_detail
