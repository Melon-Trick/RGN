#pragma once
#include <rgn/motion/control/cbs/pairs/pair_metadata_source.h>
#include <rgn/motion/control/cbs/coupling_bounds/admitted_pair_history_extent.h>
#include <rgn/motion/control/cbs/coupling_bounds/positive_word_identity_retention.h>
#include <rgn/motion/control/cbs/coupling_bounds/retained_pair_cycle_hint.h>
#include <rgn/motion/control/cbs/coupling_bounds/triangle_hint_contract.h>
namespace rgn::coordination_detail {
struct CbsWordPairHistoryFactory {
    template <CbsPairMetadataOwner Owner>
    auto operator()(Owner& owner) const noexcept {
        if constexpr (CbsPairPositiveObservationStorage<Owner>)
            return CbsPairCycleHint<CbsPairMetadataSource<Owner>, CbsPositiveWordIdentityRetention>(
                CbsPairMetadataSource<Owner>{owner});
        else
            return CbsWordPairCycleHint<CbsPairMetadataSource<Owner>, CbsAdmittedPairHistoryExtent>(
                CbsPairMetadataSource<Owner>{owner});
    }
};
} // namespace rgn::coordination_detail
