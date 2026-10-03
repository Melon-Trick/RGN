#pragma once

#include <rgn/motion/control/reservation_cbs_pair_contact.h>

namespace rgn::coordination_detail {
// Borrow the first-contact fallback. Guess only real segments through the shared
// index witness kernel; a missed guess delegates completely. A hit may be later
// than the first contact, so only the weaker existence contract is satisfied.
template <class FirstContact>
class CbsPairWitness {
public:
    static constexpr auto contactOrder = CbsPairContactOrder::witness;
    explicit CbsPairWitness(const FirstContact& fallback) : fallback_(fallback) {}

    template <class Expand>
        requires CbsFirstContactOracle<FirstContact, Expand>
    [[nodiscard]] std::optional<double> operator()(ReservationTrajectoryIndex::View first,
                                                   ReservationTrajectoryIndex::View second,
                                                   double radius,
                                                   const Expand& expand) const {
        return ReservationTrajectoryIndex::witness(first, second, radius, expand, fallback_);
    }

private:
    const FirstContact& fallback_;
};
} // namespace rgn::coordination_detail
