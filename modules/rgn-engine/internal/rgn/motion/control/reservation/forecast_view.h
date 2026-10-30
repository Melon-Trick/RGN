#pragma once

#include <rgn/motion/control/navigation_reservation_catalog.h>
#include <rgn/planning/coordination/points/read_view.h>

#include <cstddef>
#include <optional>
#include <ranges>
#include <span>
#include <type_traits>

namespace rgn::motion_detail {
/// Borrow metadata and immutable logical points for one synchronous operation.
/// Source metadata/storage must outlive all views and may not move or mutate.
/// O(1) adaptation/read/storage; no forecast copy, allocation, geometry or clock.
struct ReservationScheduleReadView {
    PathStatus status;
    coordination_detail::ReservationPointReadView points;
    const MovementState& terminal;
    std::size_t steps;
};
struct ReservationPreparedReadView {
    const NavigationReservationExecution& execution;
    const MovementState& observed;
    ReservationScheduleReadView schedule;
    bool canWait;

    ReservationPreparedReadView(const NavigationPreparedReservation& source) noexcept
        : execution(source.execution), observed(source.observed),
          schedule{source.schedule.status,
                   coordination_detail::ReservationPointReadView(source.schedule.points),
                   source.schedule.terminal,
                   source.schedule.steps},
          canWait(source.canWait) {}
    ReservationPreparedReadView(const NavigationReservationExecution& executionValue,
                                const MovementState& observation,
                                ReservationScheduleReadView prediction,
                                bool wait) noexcept
        : execution(executionValue), observed(observation), schedule(prediction), canWait(wait) {}
};

/// Raw public inputs and internal forecast views obey the same borrowed range
/// contract. Metadata references point into owners, not temporary adapter values.
/// Access is O(1), iteration over R routes O(R), retained/auxiliary storage O(1).
/// No callbacks, allocation, ownership transfer or physical work is performed.
class ReservationRouteReadView {
public:
    template <std::ranges::contiguous_range Range>
        requires(std::is_same_v<std::ranges::range_value_t<Range>, NavigationPreparedReservation>
                 || std::is_same_v<std::ranges::range_value_t<Range>, ReservationPreparedReadView>)
    ReservationRouteReadView(const Range& source) noexcept {
        if constexpr (std::is_same_v<std::ranges::range_value_t<Range>,
                                     NavigationPreparedReservation>)
            raw_ = source;
        else
            views_ = source;
    }
    [[nodiscard]] std::size_t size() const noexcept {
        return views_.empty() ? raw_.size() : views_.size();
    }
    [[nodiscard]] bool empty() const noexcept {
        return size() == 0;
    }
    [[nodiscard]] ReservationPreparedReadView operator[](std::size_t index) const noexcept {
        return views_.empty() ? ReservationPreparedReadView(raw_[index]) : views_[index];
    }
    [[nodiscard]] ReservationPreparedReadView front() const noexcept {
        return (*this)[0];
    }
    struct Iterator {
        const ReservationRouteReadView* source;
        std::size_t index;
        [[nodiscard]] ReservationPreparedReadView operator*() const noexcept {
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

private:
    std::span<const NavigationPreparedReservation> raw_;
    std::span<const ReservationPreparedReadView> views_;
};
struct ReservationCatalogReadView {
    ReservationRouteReadView routes;
    std::optional<NavigationReservationDestination> destination = std::nullopt;
};
} // namespace rgn::motion_detail
