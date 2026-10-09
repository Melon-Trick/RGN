#pragma once
#include <rgn/motion/control/cbs/route_masks/certified_byte.h>
#include <rgn/motion/control/cbs/route_masks/full_word.h>
namespace rgn::coordination_detail {
using CbsDefaultRouteMaskStorage = ReservationFullWordRouteMasks;
// Cardinality captured once with the existing owner loop. Both policies use the
// same uint64 arithmetic and subset mutation kernel; no algorithm dispatch below.
template <class Run>
auto withCbsRouteMaskStorage(std::size_t maximumRoutes, const Run& run) {
    const ReservationCertifiedByteRouteMasks compact;
    if (compact.supports(maximumRoutes))
        return run(compact);
    return run(CbsDefaultRouteMaskStorage{});
}
} // namespace rgn::coordination_detail
