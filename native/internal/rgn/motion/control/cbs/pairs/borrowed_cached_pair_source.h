#pragma once
#include <rgn/motion/control/cbs/coupling_bounds/cached_history_source_contract.h>
namespace rgn::coordination_detail {
// Borrow an arbitrary conforming source without copying it or its owner.
// Lifetime is strictly synchronous; the underlying owner remains pinned/live.
template <CbsPairCachedHistorySource Source>
class CbsBorrowedCachedPairSource {
    const Source* source_;

public:
    explicit CbsBorrowedCachedPairSource(const Source& source) noexcept : source_(&source) {}
    auto operator()() const noexcept {
        return (*source_)();
    }
    void record(CbsRoutePairQuery query) const noexcept {
        source_->record(query);
    }
    bool retained(CbsRoutePairQuery query) const noexcept {
        return source_->retained(query);
    }
};
} // namespace rgn::coordination_detail
