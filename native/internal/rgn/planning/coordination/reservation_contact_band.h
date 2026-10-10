#pragma once
#include <rgn/planning/coordination/contact_bands/following_probe.h>
#include <rgn/planning/coordination/contact_bands/positive_scan.h>

namespace rgn::coordination_detail {
// Central composition; consumers share the scan/probe contract.
using ReservationContactBand =
    ReservationPositiveContactBand<ReservationFollowingContactProbeFactory>;
} // namespace rgn::coordination_detail
