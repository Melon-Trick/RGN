#pragma once
#include <rgn/motion/constraints/movement_state_identity.h>
#include <rgn/motion/control/reservation/forecast_view.h>

#include <bit>
#include <cstddef>
#include <cstdint>

namespace rgn::coordination_detail {
// Exact identity within the prepared-occupancy contract, with no approximate geometric merge.
// The first source index remains the representative; its host provenance is never replaced.
template <class Expand>
bool identicalReservationForecast(const motion_detail::ReservationPreparedReadView& a,
                                  const motion_detail::ReservationPreparedReadView& b,
                                  const Expand& expand) {
    expand();
    if (a.execution.table != b.execution.table || a.execution.identity != b.execution.identity
        || a.execution.revision != b.execution.revision
        || !motion_detail::identicalFloat(a.execution.radius, b.execution.radius)
        || !motion_detail::identicalVector(a.execution.centerOffset, b.execution.centerOffset)
        || !motion_detail::identicalMovementState(a.observed, b.observed) || a.canWait != b.canWait
        || a.schedule.status != b.schedule.status || a.schedule.steps != b.schedule.steps
        || !motion_detail::identicalMovementState(a.schedule.terminal, b.schedule.terminal)
        || a.schedule.points.size() != b.schedule.points.size())
        return false;
    for (std::size_t point = 0; point < a.schedule.points.size(); ++point) {
        expand();
        const auto& x = a.schedule.points[point];
        const auto& y = b.schedule.points[point];
        if (!motion_detail::identicalVector(x.position, y.position)
            || std::bit_cast<std::uint64_t>(x.seconds) != std::bit_cast<std::uint64_t>(y.seconds))
            return false;
    }
    return true;
}
} // namespace rgn::coordination_detail
