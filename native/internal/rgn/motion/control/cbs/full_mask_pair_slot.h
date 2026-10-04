#pragma once
#include <rgn/framework/hashing/hash_mix.h>
#include <rgn/motion/control/reservation_pair_slot_selection_contract.h>
namespace rgn::coordination_detail {
struct CbsFullMaskPairSlot {
    std::size_t operator()(const CbsPairEstimateKey&, const CbsPairEstimateKey& minimum) const {
        std::size_t hash{};
        for (auto word : minimum)
            hash = foundation_detail::combineHash(hash, word);
        return foundation_detail::mixHash64(hash);
    }
};
static_assert(CbsPairSlotSelection<CbsFullMaskPairSlot>);
} // namespace rgn::coordination_detail
