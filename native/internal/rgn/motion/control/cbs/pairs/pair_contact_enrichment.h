#pragma once

#include <rgn/motion/control/cbs/pairs/pair_geometry.h>
#include <rgn/planning/coordination/reservation_contact_band.h>

#include <algorithm>
#include <cstdint>
#include <optional>

namespace rgn::coordination_detail {
// Implements ReservationContactEnrichment for a previously admitted relative
// domain and engaged witness. Exactly one normalized departure is zero. Reuse
// the positive-only contact-band kernel; no cache/diagnostics or new work charge.
// Geometry and execution callback are borrowed for this synchronous search.
template <class Expand>
class CbsPairContactEnrichment {
public:
    CbsPairContactEnrichment(const CbsPairGeometry& geometry,
                             std::size_t delaySteps,
                             const Expand& expand)
        : geometry_(geometry), delaySteps_(delaySteps), expand_(expand) {}

    [[nodiscard]] std::uint64_t operator()(std::size_t a,
                                           motion_detail::ReservationDepartureOption first,
                                           std::size_t b,
                                           motion_detail::ReservationDepartureOption second,
                                           const std::optional<double>& hit,
                                           std::uint64_t known,
                                           std::uint64_t hits) const {
        const auto moving = second.tick ? geometry_.view(b, second) : geometry_.view(a, first);
        const auto fixed = second.tick ? geometry_.view(a, first) : geometry_.view(b, second);
        return ReservationContactBand::certify(moving,
                                               fixed,
                                               geometry_.radius(a, first, b, second),
                                               *hit,
                                               geometry_.quantum,
                                               std::max(first.tick, second.tick),
                                               delaySteps_,
                                               known,
                                               hits,
                                               expand_);
    }

private:
    const CbsPairGeometry& geometry_;
    std::size_t delaySteps_;
    const Expand& expand_;
};
} // namespace rgn::coordination_detail
