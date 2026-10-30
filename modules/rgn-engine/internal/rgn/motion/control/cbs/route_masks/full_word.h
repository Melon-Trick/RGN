#pragma once
#include <rgn/motion/control/cbs/route_masks/unsigned_word.h>

#include <cstdint>
namespace rgn::coordination_detail {
using ReservationFullWordRouteMasks = ReservationUnsignedRouteMaskWord<std::uint64_t>;
static_assert(ReservationRouteMaskStorage<ReservationFullWordRouteMasks>);
} // namespace rgn::coordination_detail
