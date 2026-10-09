#pragma once
#include <rgn/motion/control/cbs/coupling_bounds/pair_cycle_hint.h>
#include <rgn/motion/control/cbs/coupling_bounds/word_pair_identity_retention.h>

namespace rgn::coordination_detail {
// Compatibility facade for the existing full-identity word history family.
// The shared engine owns graph/traversal; this strategy selects the ring
// representation and admitted extent without additional state.
template <CbsPairHistoryWordSource Source, CbsPairHistoryExtent Extent = CbsFixedPairHistoryExtent>
class CbsWordPairCycleHint : public CbsPairCycleHint<Source, CbsWordPairIdentityRetention<Extent>> {
    using Base = CbsPairCycleHint<Source, CbsWordPairIdentityRetention<Extent>>;

public:
    explicit CbsWordPairCycleHint(Source source) noexcept : Base(std::move(source)) {}
};
} // namespace rgn::coordination_detail
