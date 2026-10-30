#pragma once

#include <rgn/planning/coordination/reservation_trajectory_index.h>

#include <cstdint>

namespace rgn::coordination_detail {
// Own the spatial index, borrow its trajectory points. Their snapshot and the
// index's PMR resource must outlive this occupant and all views of its index.
struct CbsIndexedOccupant {
    std::uint64_t identity;
    float radius;
    ReservationTrajectoryIndex trajectory;
};
} // namespace rgn::coordination_detail
