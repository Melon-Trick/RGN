#pragma once
#include <rgn/motion/control/reservation_route_pair_envelope_contract.h>

#include <algorithm>
namespace rgn::coordination_detail {
// Pure reduction over at most two lower corners; empty corners prove that
// this certified window contains no feasible descendant. No scalar arithmetic.
struct CbsFixedPairObjectiveFloor {
    template <CbsPairEnvelopeWholeObjective Objective>
    CbsRoutePairEnvelopeEstimate operator()(std::size_t a,
                                            std::size_t b,
                                            const CbsFixedPairEnvelopeEstimate& estimate,
                                            const Objective& objective) const {
        if (!estimate.envelope)
            return {std::nullopt, estimate.scalar.exact && !estimate.scalar.cost};
        CbsRoutePairEnvelopeEstimate result;
        for (const auto& corner : estimate.envelope->lowerCorners())
            if (corner) {
                const auto value = objective(a, b, *corner);
                result.cost = result.cost ? std::min(*result.cost, value) : value;
            }
        return result;
    }
};
} // namespace rgn::coordination_detail
