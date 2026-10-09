#pragma once
#include <rgn/motion/control/cbs/coupling_bounds/triangle_hint_contract.h>
namespace rgn::coordination_detail {
// Borrowed pinned words and positive complete cache-identity provenance from one
// query-local owner. No admission, charge, allocation, host or cost/certificate.
// Current node queries are immutable; presence may vanish before a paid probe.
template <class Source>
concept CbsPairCachedHistorySource =
    CbsPairHistoryWordSource<Source> && requires(const Source& source, CbsRoutePairQuery query) {
        { source.retained(query) } noexcept -> std::same_as<bool>;
        { source.record(query) } noexcept -> std::same_as<void>;
    };
} // namespace rgn::coordination_detail
