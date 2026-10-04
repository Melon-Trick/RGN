#pragma once
#include <rgn/motion/control/reservation_difference_bounds_contract.h>

#include <cassert>
#include <limits>
#include <type_traits>
namespace rgn::coordination_detail {
// One indexing kernel, borrowed admitted storage. The layout certifies the
// entire maximum tick range before allocation; all arithmetic remains int64.
template <class Value>
    requires std::signed_integral<std::remove_const_t<Value>>
class ReservationZeroDiagonalDifferenceBoundsStorageView {
    std::span<Value> values_;
    std::size_t count_;
    std::size_t index(std::size_t from, std::size_t to) const {
        return from * (count_ - 1) + to - static_cast<std::size_t>(to > from);
    }

public:
    using Storage = std::remove_const_t<Value>;
    ReservationZeroDiagonalDifferenceBoundsStorageView(std::span<Value> values, std::size_t count)
        : values_(values), count_(count) {}
    ReservationDifferenceBound get(std::size_t from, std::size_t to) const {
        return from == to ? 0 : static_cast<ReservationDifferenceBound>(values_[index(from, to)]);
    }
    void set(std::size_t from, std::size_t to, ReservationDifferenceBound value) const
        requires(!std::is_const_v<Value>)
    {
        if (from == to) {
            assert(value == 0 && "closed difference bounds retain a zero diagonal");
            return;
        }
        assert(value >= std::numeric_limits<Value>::min()
               && value <= std::numeric_limits<Value>::max());
        values_[index(from, to)] = static_cast<Value>(value);
    }
    std::span<const Storage> values() const {
        return values_;
    }
};
} // namespace rgn::coordination_detail
