#pragma once
#include <rgn/motion/control/coupling_bounds/admitted_pair_history_extent.h>
#include <rgn/motion/control/coupling_bounds/retained_pair_cycle_hint.h>
#include <rgn/motion/control/reservation_pair_metadata_contract.h>
#include <rgn/motion/control/reservation_triangle_hint_contract.h>
namespace rgn::coordination_detail {
// Value facade borrowing the stable query-local cache owner. It never admits
// memory/work; the first ordinary paid read creates and zeroes cache cells.
template <CbsPairMetadataOwner Owner>
class CbsPairMetadataSource {
    Owner* owner_;

public:
    explicit CbsPairMetadataSource(Owner& owner) noexcept : owner_(&owner) {}
    auto operator()() const noexcept {
        return owner_->metadataWords();
    }
};
struct CbsWordPairHistoryFactory {
    template <CbsPairMetadataOwner Owner>
    auto operator()(Owner& owner) const noexcept {
        return CbsWordPairCycleHint<CbsPairMetadataSource<Owner>, CbsAdmittedPairHistoryExtent>(
            CbsPairMetadataSource<Owner>{owner});
    }
};
} // namespace rgn::coordination_detail
