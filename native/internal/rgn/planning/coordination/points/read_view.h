#pragma once

#include <rgn/planning/coordination/navigation_reservations.h>

#include <cstddef>
#include <span>

namespace rgn::coordination_detail {
/// Borrowed immutable sequence of logical timed points. Positions and seconds
/// preserve the source primitives, including signed-zero bits; access returns a
/// value, never a reference into a promised contiguous representation. Indices
/// must be below size(), and front() requires a nonempty sequence. Owners keep
/// their storage alive, immutable and at the same address through every view.
/// Copies/moves borrow the same source; there is no ownership transfer, heap,
/// callback, world access, timestamp construction or floating arithmetic.
/// O(1) construction/copy/size/read and O(1) retained storage; validation, physical
/// observations, cancellation, allocation and publication remain with owners.
class ReservationPointReadView {
public:
    explicit ReservationPointReadView(std::span<const NavigationTimedPoint> points) noexcept
        : points_(points) {}

    [[nodiscard]] std::size_t size() const noexcept {
        return points_.size();
    }
    [[nodiscard]] NavigationTimedPoint operator[](std::size_t index) const noexcept {
        return points_[index];
    }
    [[nodiscard]] NavigationTimedPoint front() const noexcept {
        return (*this)[0];
    }
    /// Opaque borrow witness for lifetime checks. No contiguous point pointer or
    /// geometry/cache identity is promised by this address.
    [[nodiscard]] const void* borrowedStorage() const noexcept {
        return points_.data();
    }

private:
    std::span<const NavigationTimedPoint> points_;
};
} // namespace rgn::coordination_detail
