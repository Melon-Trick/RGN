#pragma once
#include <rgn/motion/control/cbs/pair_query_identity.h>
#include <rgn/motion/control/reservation_pair_slot_selection_contract.h>
namespace rgn::coordination_detail {
struct CbsFirstScalarPairSlot {
    std::size_t operator()(const CbsPairEstimateKey& first, const CbsPairEstimateKey&) const {
        return CbsPairQueryIdentity::slot(first);
    }
};
static_assert(CbsPairSlotSelection<CbsFirstScalarPairSlot>);
} // namespace rgn::coordination_detail
