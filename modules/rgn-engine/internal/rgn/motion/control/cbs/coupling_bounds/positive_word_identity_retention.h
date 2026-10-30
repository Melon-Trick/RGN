#pragma once
#include <rgn/motion/control/cbs/coupling_bounds/admitted_pair_history_extent.h>
#include <rgn/motion/control/cbs/coupling_bounds/word_pair_identity_retention.h>
#include <rgn/motion/control/cbs/coupling_bounds/cached_history_source_contract.h>
namespace rgn::coordination_detail {
struct CbsPositiveWordIdentityRetention
    : CbsWordPairIdentityRetention<CbsAdmittedPairHistoryExtent> {
    using Base = CbsWordPairIdentityRetention<CbsAdmittedPairHistoryExtent>;
    template <CbsPairCachedHistorySource Source, class View>
    void record(const Source& source, const View& words, CbsRoutePairQuery query) const noexcept {
        Base::record(source, words, query);
        source.record(query);
    }
};
} // namespace rgn::coordination_detail
