#pragma once
#include <rgn/motion/control/cbs/pairs/borrowed_cached_pair_source.h>
#include <rgn/motion/control/cbs/coupling_bounds/cache_pair_identity_retention.h>
#include <rgn/motion/control/cbs/coupling_bounds/pair_cycle_hint.h>
#include <rgn/motion/control/cbs/pair_matching/matching_refinement_eligibility_contract.h>
namespace rgn::coordination_detail {
struct CbsRetainedIdentityOpportunity {
    template <CbsPairCachedHistorySource Source, class Hint, class Query>
    bool operator()(const Source& source,
                    const Hint& hints,
                    const Query& query,
                    std::size_t count) const noexcept {
        if (count > CbsPairCycleWordLayout::actors)
            return false;
        const auto currentActors = count == CbsPairCycleWordLayout::actors
                                       ? ~std::uint64_t{0}
                                       : (std::uint64_t{1} << count) - 1;
        const CbsBorrowedCachedPairSource borrowed(source);
        const CbsPairCycleHint<decltype(borrowed), CbsCachePairIdentityRetention> cached(borrowed);
        for (std::size_t a = 0; a < count; ++a)
            for (std::size_t b = a + 1; b < count && b + 1 < CbsPairCycleWordLayout::actors; ++b) {
                const auto pair = query(a, b);
                if (source.retained(pair)
                    && ((cached.candidates(pair, query) & ~hints.candidates(pair, query))
                        & currentActors & (~std::uint64_t{0} << (b + 1))))
                    return true;
            }
        return false;
    }
};
} // namespace rgn::coordination_detail
