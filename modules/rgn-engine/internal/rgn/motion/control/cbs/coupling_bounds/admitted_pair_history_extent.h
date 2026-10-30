#pragma once
#include <rgn/motion/control/cbs/coupling_bounds/history_extent_contract.h>
namespace rgn::coordination_detail {
struct CbsAdmittedPairHistoryExtent {
    static constexpr std::size_t minimumRecords = 1;
    std::size_t
    operator()(std::size_t total, std::size_t prefix, std::size_t record) const noexcept {
        if (total < prefix || !record)
            return 0;
        return (total - prefix) / record;
    }
};
static_assert(CbsPairHistoryExtent<CbsAdmittedPairHistoryExtent>);
} // namespace rgn::coordination_detail
