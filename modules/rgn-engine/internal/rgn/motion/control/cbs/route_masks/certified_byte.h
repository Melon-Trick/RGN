#pragma once
#include <rgn/motion/control/cbs/route_masks/unsigned_word.h>

#include <cstdint>
namespace rgn::coordination_detail {
using ReservationCertifiedByteRouteMasks = ReservationUnsignedRouteMaskWord<std::uint8_t>;
static_assert(ReservationRouteMaskStorage<ReservationCertifiedByteRouteMasks>);
} // namespace rgn::coordination_detail
