#pragma once
#include <rgn/motion/control/cbs/relative_conflicts/slot_selection_contract.h>
namespace rgn::coordination_detail {
struct CbsDirectRelativeConflictSlot {
    template <CbsRelativeConflictMetadataLookup Lookup>
    std::size_t operator()(std::size_t capacity,
                           std::size_t hash,
                           const CbsRelativeConflictKey&,
                           const Lookup&) const noexcept {
        return hash % capacity;
    }
};
} // namespace rgn::coordination_detail
