#pragma once
#include <rgn/motion/control/cbs/full_mask_pair_slot.h>
#include <rgn/motion/control/cbs/pair_query_identity.h>
#include <rgn/motion/control/reservation_retained_matching_pair_contract.h>

#include <bit>
namespace rgn::coordination_detail {
// No new solve: read one exact identity under the common charged cache contract.
struct CbsRetainedCompletePairMinimum {
    template <class Context, class Storage>
    std::optional<CbsMatchingPairCertificate>
    operator()(Context& context, const CbsRoutePairQuery& query, Storage& storage) const {
        const auto a = static_cast<std::size_t>(std::countr_zero(query.firstRoutes)),
                   b = static_cast<std::size_t>(std::countr_zero(query.secondRoutes));
        const auto scalar = CbsPairQueryIdentity::scalar(
            query.a, query.b, {a, query.firstTick}, {b, query.secondTick});
        std::optional<CbsPairEstimate> value;
        if (std::has_single_bit(query.firstRoutes) && std::has_single_bit(query.secondRoutes))
            value = storage.lookup(scalar,
                                   CbsPairEstimateKind::route,
                                   CbsPairQueryIdentity::slot(scalar),
                                   context.maximumNodes,
                                   context.expand);
        else {
            const CbsPairEstimateKey key{query.a,
                                         query.b,
                                         query.firstRoutes,
                                         query.secondRoutes,
                                         query.firstTick,
                                         query.secondTick};
            value = storage
                        .probe(key,
                               scalar,
                               CbsFullMaskPairSlot{}(scalar, key),
                               context.maximumNodes,
                               context.expand)
                        .minimum;
        }
        if (!value || !value->exact)
            return std::nullopt;
        return CbsMatchingPairCertificate{value->cost, false};
    }
};
} // namespace rgn::coordination_detail
