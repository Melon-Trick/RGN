#pragma once
#include <rgn/motion/control/cbs/pair_query_identity.h>
#include <rgn/motion/control/reservation_pair_slot_selection_contract.h>
namespace cbs_test::pair_slot_reference {
// Historical addressing policy retained only for differential regressions.
// Production selects the complete-mask policy through its shared composition.
struct FirstScalarPairSlot {
    std::size_t operator()(const rgn::coordination_detail::CbsPairEstimateKey& first,
                           const rgn::coordination_detail::CbsPairEstimateKey&) const {
        return rgn::coordination_detail::CbsPairQueryIdentity::slot(first);
    }
};
static_assert(rgn::coordination_detail::CbsPairSlotSelection<FirstScalarPairSlot>);
} // namespace cbs_test::pair_slot_reference
