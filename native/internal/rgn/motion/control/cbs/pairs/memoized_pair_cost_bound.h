#pragma once
#include <rgn/motion/control/cbs/pairs/pair_estimate_slots.h>
#include <rgn/motion/control/cbs/pairs/pair_query_identity.h>
#include <rgn/motion/control/cbs/pairs/cost_bound_contract.h>

#include <cstddef>
#include <limits>
#include <memory_resource>
#include <optional>
#include <utility>
namespace rgn::coordination_detail {
// Same-key paid memoization of a borrowed-context scalar strategy. The
// composition chooses its implementation; completed results alone are retained.
// Capacity, identities, cutoff completeness and cancellation order are shared.
// Query-local owner: the strategy is stored by value, context is synchronous
// and never retained. Empty built-in strategies add no storage. This mutable
// cache is not a service shared across simultaneous previews.
template <class Strategy, CbsPairMinimumProbeStorage Storage = CbsPairEstimateSlots>
class CbsMemoizedPairCostBound {
public:
    CbsMemoizedPairCostBound(std::size_t maximum,
                             std::pmr::memory_resource* memory,
                             Strategy strategy = {})
        : maximum_(maximum), costs_(memory), strategy_(std::move(strategy)) {}
    template <class Context>
    std::optional<double> estimate(Context& context,
                                   std::size_t a,
                                   std::size_t b,
                                   motion_detail::ReservationDepartureOption minimumA,
                                   motion_detail::ReservationDepartureOption minimumB,
                                   double ceiling = std::numeric_limits<double>::infinity()) {
        return certificate(context, a, b, minimumA, minimumB, ceiling).cost;
    }
    template <class Context>
    CbsPairEstimate certificate(Context& context,
                                std::size_t a,
                                std::size_t b,
                                motion_detail::ReservationDepartureOption minimumA,
                                motion_detail::ReservationDepartureOption minimumB,
                                double ceiling) {
        const auto key = CbsPairQueryIdentity::scalar(a, b, minimumA, minimumB);
        const auto hash = CbsPairQueryIdentity::slot(key);
        const auto cached = costs_.lookup(
            key, CbsPairEstimateKind::route, hash, context.maximumNodes, context.expand);
        return estimateAfterProbe(context, a, b, minimumA, minimumB, ceiling, cached);
    }
    // Synchronous same-key probe result. The caller has charged and read this
    // slot once; calculate on a miss without another lookup, then publish the
    // scalar certificate.
    template <class Context>
    CbsPairEstimate estimateAfterProbe(Context& context,
                                       std::size_t a,
                                       std::size_t b,
                                       motion_detail::ReservationDepartureOption minimumA,
                                       motion_detail::ReservationDepartureOption minimumB,
                                       double ceiling,
                                       std::optional<CbsPairEstimate> cached) {
        if (cached && (cached->exact || (cached->cost && *cached->cost >= ceiling)))
            return *cached;
        static_assert(CbsPairCostBoundStrategy<Strategy, Context>);
        const auto result = strategy_(context, a, b, minimumA, minimumB, maximum_, ceiling);
        const auto key = CbsPairQueryIdentity::scalar(a, b, minimumA, minimumB);
        costs_.remember(key, CbsPairEstimateKind::route, CbsPairQueryIdentity::slot(key), result);
        return result;
    }

    Storage& cacheSlots() {
        return costs_;
    }

private:
    std::size_t maximum_;
    Storage costs_;
    [[no_unique_address]] Strategy strategy_;
};
} // namespace rgn::coordination_detail
