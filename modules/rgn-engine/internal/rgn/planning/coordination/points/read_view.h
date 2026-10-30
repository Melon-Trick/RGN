#pragma once

#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/coordination/points/packed_point.h>

#include <cstddef>
#include <span>
#include <variant>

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
    explicit ReservationPointReadView(std::span<const PackedReservationPoint> points) noexcept
        : points_(points) {}

    [[nodiscard]] std::size_t size() const noexcept {
        return std::visit([](auto points) { return points.size(); }, points_);
    }
    [[nodiscard]] NavigationTimedPoint operator[](std::size_t index) const noexcept {
        if (const auto* raw = std::get_if<std::span<const NavigationTimedPoint>>(&points_))
            return (*raw)[index];
        return std::get<std::span<const PackedReservationPoint>>(points_)[index].value();
    }
    [[nodiscard]] NavigationTimedPoint front() const noexcept {
        return (*this)[0];
    }
    [[nodiscard]] NavigationTimedPoint back() const noexcept {
        return (*this)[size() - 1];
    }
    [[nodiscard]] bool empty() const noexcept {
        return size() == 0;
    }
    struct Iterator {
        const ReservationPointReadView* source;
        std::size_t index;
        [[nodiscard]] NavigationTimedPoint operator*() const noexcept {
            return (*source)[index];
        }
        Iterator& operator++() noexcept {
            ++index;
            return *this;
        }
        bool operator==(const Iterator&) const = default;
    };
    [[nodiscard]] Iterator begin() const noexcept {
        return {this, 0};
    }
    [[nodiscard]] Iterator end() const noexcept {
        return {this, size()};
    }
    /// Opaque borrow witness for lifetime checks. No contiguous point pointer or
    /// geometry/cache identity is promised by this address.
    [[nodiscard]] const void* borrowedStorage() const noexcept {
        return std::visit([](auto points) -> const void* { return points.data(); }, points_);
    }

private:
    std::variant<std::span<const NavigationTimedPoint>, std::span<const PackedReservationPoint>>
        points_;
};
} // namespace rgn::coordination_detail
