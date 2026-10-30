#pragma once
#include <rgn/motion/control/cbs/relative_conflicts/key_layout_contract.h>
namespace rgn::coordination_detail {
struct CbsFullRelativeConflictKey {
    using StoredKey = CbsRelativeConflictKey;
    constexpr bool supports(CbsRelativeConflictKey) const noexcept {
        return true;
    }
    constexpr std::optional<StoredKey> encode(CbsRelativeConflictKey key) const noexcept {
        return key;
    }
    constexpr CbsRelativeConflictKey decode(StoredKey key) const noexcept {
        return key;
    }
};
static_assert(CbsRelativeConflictKeyLayout<CbsFullRelativeConflictKey>);
} // namespace rgn::coordination_detail
