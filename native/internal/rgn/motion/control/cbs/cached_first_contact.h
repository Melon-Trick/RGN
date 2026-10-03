#pragma once

#include <rgn/motion/control/reservation_cbs_pair_contact.h>
#include <rgn/planning/coordination/reservation_conflict_cache.h>

namespace rgn::coordination_detail {
// Borrow the per-preview cache; retain its exact first-contact kernel, keys,
// work accounting and eviction semantics. No additional allocation or ownership.
class CbsCachedFirstContact {
public:
    static constexpr auto contactOrder = CbsPairContactOrder::first;
    explicit CbsCachedFirstContact(ReservationConflictCache& cache) : cache_(cache) {}

    template <class Expand>
    [[nodiscard]] std::optional<double> operator()(ReservationTrajectoryIndex::View first,
                                                   ReservationTrajectoryIndex::View second,
                                                   double radius,
                                                   const Expand& expand) const {
        return cache_.conflict(first, second, radius, expand);
    }

private:
    ReservationConflictCache& cache_;
};
} // namespace rgn::coordination_detail
