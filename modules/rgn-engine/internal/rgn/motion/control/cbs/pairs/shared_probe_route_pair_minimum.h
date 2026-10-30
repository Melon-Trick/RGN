#pragma once
#include <rgn/motion/control/cbs/pairs/full_mask_pair_slot.h>
#include <rgn/motion/control/cbs/pairs/pair_query_identity.h>
#include <rgn/motion/control/cbs/pairs/route_pair_minimum.h>
#include <rgn/motion/control/cbs/pairs/route_pair_paid_estimate_contract.h>

#include <utility>
namespace rgn::coordination_detail {
// Shared primed read, canonical kernel unchanged. On a cold miss its first scalar
// query consumes that read, so neither a hidden quota credit nor an extra read is used.
// Address selection never replaces identity checks on the masks or first scalar.
template <CbsPairSlotSelection SelectSlot = CbsFullMaskPairSlot>
struct CbsSharedProbeRoutePairMinimum {
    SelectSlot selectSlot{};
    template <class Context,
              CbsPairMinimumProbeStorage Storage,
              CbsPairEstimateOracle Oracle,
              CbsPrimedPairEstimateOracle First>
    CbsPairEstimate estimate(Context& context,
                             const CbsRoutePairQuery& query,
                             double current,
                             Storage& storage,
                             const Oracle& oracle,
                             const First& firstOracle) const {
        const CbsRoutePairMinimum kernel;
        if (std::has_single_bit(query.firstRoutes) && std::has_single_bit(query.secondRoutes))
            return kernel(context, query, current, oracle);
        const auto a = static_cast<std::size_t>(std::countr_zero(query.firstRoutes)),
                   b = static_cast<std::size_t>(std::countr_zero(query.secondRoutes));
        const auto scalarKey = CbsPairQueryIdentity::scalar(
            query.a, query.b, {a, query.firstTick}, {b, query.secondTick});
        const CbsPairEstimateKey key{query.a,
                                     query.b,
                                     query.firstRoutes,
                                     query.secondRoutes,
                                     query.firstTick,
                                     query.secondTick};
        const auto slot = selectSlot(scalarKey, key);
        const auto probe =
            storage.probe(key, scalarKey, slot, context.maximumNodes, context.expand);
        if (probe.minimum
            && (probe.minimum->exact || (probe.minimum->cost && *probe.minimum->cost <= current)))
            return *probe.minimum;
        bool first = true;
        CbsPairEstimate firstValue;
        const auto primed = [&](motion_detail::ReservationDepartureOption x,
                                motion_detail::ReservationDepartureOption y,
                                double ceiling) {
            if (std::exchange(first, false)) {
                firstValue = firstOracle(x, y, ceiling, probe.scalar);
                return firstValue.cost;
            }
            return oracle(x, y, ceiling);
        };
        const auto result = kernel(context, query, current, primed);
        storage.rememberMinimum(key, slot, result, firstValue);
        return result;
    }
    // Compatibility projection of the typed result, not another algorithm or
    // query. No selector copy, second read, retained view or new scratch owner.
    template <class Context,
              CbsPairMinimumProbeStorage Storage,
              CbsPairEstimateOracle Oracle,
              CbsPrimedPairEstimateOracle First>
    std::optional<double> operator()(Context& context,
                                     const CbsRoutePairQuery& query,
                                     double current,
                                     Storage& storage,
                                     const Oracle& oracle,
                                     const First& firstOracle) const {
        static_assert(CbsRoutePairPaidEstimateStrategy<CbsSharedProbeRoutePairMinimum,
                                                       Context,
                                                       Storage,
                                                       Oracle,
                                                       First>);
        return estimate(context, query, current, storage, oracle, firstOracle).cost;
    }
};
} // namespace rgn::coordination_detail
