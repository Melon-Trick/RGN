#pragma once
#include <rgn/motion/control/reservation_difference_bounds_contract.h>

#include <cassert>
#include <limits>
namespace rgn::coordination_detail {
class ReservationZeroDiagonalDifferenceBoundsView {
    std::span<ReservationDifferenceBound> values_;
    std::size_t count_;
    std::size_t index(std::size_t from, std::size_t to) const {
        return from * (count_ - 1) + to - static_cast<std::size_t>(to > from);
    }

public:
    ReservationZeroDiagonalDifferenceBoundsView(std::span<ReservationDifferenceBound> values,
                                                std::size_t count)
        : values_(values), count_(count) {}
    ReservationDifferenceBound get(std::size_t from, std::size_t to) const {
        return from == to ? 0 : values_[index(from, to)];
    }
    void set(std::size_t from, std::size_t to, ReservationDifferenceBound value) const {
        if (from == to) {
            assert(value == 0 && "closed difference bounds retain a zero diagonal");
            return;
        }
        values_[index(from, to)] = value;
    }
    std::span<const ReservationDifferenceBound> values() const {
        return values_;
    }
};
struct ReservationZeroDiagonalDifferenceBoundsLayout {
    std::optional<std::size_t> extent(std::size_t count) const {
        if (count > 1 && count > std::numeric_limits<std::size_t>::max() / (count - 1))
            return std::nullopt;
        return count ? count * (count - 1) : 0;
    }
    auto view(std::span<ReservationDifferenceBound> values, std::size_t count) const {
        return ReservationZeroDiagonalDifferenceBoundsView(values, count);
    }
};
static_assert(ReservationDifferenceBoundsLayout<ReservationZeroDiagonalDifferenceBoundsLayout>);
} // namespace rgn::coordination_detail
