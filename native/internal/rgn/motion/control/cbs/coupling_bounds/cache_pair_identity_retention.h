#pragma once
#include <rgn/motion/control/cbs/coupling_bounds/cached_history_source_contract.h>
#include <rgn/motion/control/cbs/coupling_bounds/cycle_retention_contract.h>
namespace rgn::coordination_detail {
// Complete positively observed current identities already belong to the cache. The shared graph
// only needs its admitted prefix; no second identity ring or scratch pool.
// True presence only permits a paid probe; no cost/positivity escapes metadata.
struct CbsCachePairIdentityRetention {
    static constexpr std::size_t requiredWords = CbsPairCycleWordLayout::graphWords;
    template <CbsPairCachedHistorySource Source>
    auto admitted(const Source& source) const noexcept {
        return source().prefix(requiredWords);
    }
    template <CbsPairCachedHistorySource Source, class View>
    void record(const Source& source, const View&, CbsRoutePairQuery query) const noexcept {
        source.record(query);
    }
    template <CbsPairCachedHistorySource Source, class View>
    bool known(const Source& source, const View&, CbsRoutePairQuery query) const noexcept {
        return source.retained(query);
    }
};
} // namespace rgn::coordination_detail
