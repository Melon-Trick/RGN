#pragma once
#include <beyond_the_stars/motion/control/navigation_reservation_recovery.h>

#include <bit>
#include <cstddef>
#include <cstdint>

namespace beyond_the_stars::coordination_detail {
// Exact identity within the prepared-occupancy contract, with no approximate geometric merge.
// The first source index remains the representative; its host provenance is never replaced.
template <class Expand>
bool identicalReservationForecast(const NavigationPreparedReservation& a,
                                  const NavigationPreparedReservation& b,
                                  const Expand& expand) {
    expand();
    const auto scalar = [](float x, float y) {
        return std::bit_cast<std::uint32_t>(x) == std::bit_cast<std::uint32_t>(y);
    };
    const auto vector = [&](Vec3 x, Vec3 y) {
        return scalar(x.x, y.x) && scalar(x.y, y.y) && scalar(x.z, y.z);
    };
    const auto state = [&](const MovementState& x, const MovementState& y) {
        return vector(x.position, y.position) && vector(x.velocity, y.velocity)
               && vector(x.acceleration, y.acceleration) && vector(x.forward, y.forward)
               && vector(x.up, y.up) && x.support == y.support;
    };
    if (a.execution.table != b.execution.table || a.execution.identity != b.execution.identity
        || a.execution.revision != b.execution.revision
        || !scalar(a.execution.radius, b.execution.radius)
        || !vector(a.execution.centerOffset, b.execution.centerOffset)
        || !state(a.observed, b.observed) || a.canWait != b.canWait
        || a.schedule.status != b.schedule.status || a.schedule.steps != b.schedule.steps
        || !state(a.schedule.terminal, b.schedule.terminal)
        || a.schedule.points.size() != b.schedule.points.size())
        return false;
    for (std::size_t point = 0; point < a.schedule.points.size(); ++point) {
        expand();
        const auto& x = a.schedule.points[point];
        const auto& y = b.schedule.points[point];
        if (!vector(x.position, y.position)
            || std::bit_cast<std::uint64_t>(x.seconds) != std::bit_cast<std::uint64_t>(y.seconds))
            return false;
    }
    return true;
}
} // namespace beyond_the_stars::coordination_detail
