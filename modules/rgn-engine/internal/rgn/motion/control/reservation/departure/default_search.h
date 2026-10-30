#pragma once

#include <rgn/motion/control/reservation/departure/conservative_tick_seed.h>
#include <rgn/motion/control/reservation/departure/lazy_route.h>

namespace rgn::motion_detail {
using ReservationCanonicalRouteDeparture =
    ReservationLazyRouteDeparture<ReservationConservativeDepartureTickSeed>;
} // namespace rgn::motion_detail
