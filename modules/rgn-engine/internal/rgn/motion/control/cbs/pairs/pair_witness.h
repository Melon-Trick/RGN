#pragma once

#include <rgn/motion/control/cbs/pairs/contact_contract.h>
#include <rgn/planning/coordination/reservation_trajectory_index.h>
#include <rgn/planning/coordination/witness_hints/global_chord.h>

#include <utility>

namespace rgn::coordination_detail {
// Borrow the first-contact fallback. Guess only real segments through the shared
// index witness kernel; a missed guess delegates completely. A hit may be later
// than the first contact, so only the weaker existence contract is satisfied.
template <class FirstContact, class Hints = ReservationGlobalChordWitnessHints>
class CbsPairWitness {
public:
    static constexpr auto contactOrder = CbsPairContactOrder::witness;
    explicit CbsPairWitness(const FirstContact& fallback, Hints hints = {})
        : fallback_(fallback), hints_(std::move(hints)) {}

    template <class Expand>
        requires CbsFirstContactOracle<FirstContact, Expand>
    [[nodiscard]] std::optional<double> operator()(ReservationTrajectoryIndex::View first,
                                                   ReservationTrajectoryIndex::View second,
                                                   framework_detail::LinearRadiusSum radius,
                                                   const Expand& expand) const {
        return ReservationTrajectoryIndex::witness(
            first, second, radius, expand, fallback_, hints_);
    }

private:
    const FirstContact& fallback_;
    [[no_unique_address]] Hints hints_;
};
} // namespace rgn::coordination_detail
