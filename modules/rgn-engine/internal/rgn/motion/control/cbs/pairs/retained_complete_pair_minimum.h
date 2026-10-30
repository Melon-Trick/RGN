#pragma once
#include <rgn/motion/control/cbs/pairs/retained_pair_probe_address.h>
#include <rgn/motion/control/cbs/pair_matching/retained_matching_pair_contract.h>
namespace rgn::coordination_detail {
// No new solve: same complete address as the metadata port, one charged read.
struct CbsRetainedCompletePairMinimum {
    template <class Context, CbsPairMinimumProbeStorage Storage>
    std::optional<CbsMatchingPairCertificate>
    operator()(Context& context, const CbsRoutePairQuery& query, Storage& storage) const {
        const auto address = CbsRetainedPairProbeAddress::from(query);
        if (!address)
            return std::nullopt;
        const auto value = address->kind == CbsPairEstimateKind::route
                               ? storage.lookup(address->key,
                                                address->kind,
                                                address->hash,
                                                context.maximumNodes,
                                                context.expand)
                               : storage
                                     .probe(address->key,
                                            address->first,
                                            address->hash,
                                            context.maximumNodes,
                                            context.expand)
                                     .minimum;
        if (!value || !value->exact)
            return std::nullopt;
        return CbsMatchingPairCertificate{value->cost, false};
    }
};
} // namespace rgn::coordination_detail
