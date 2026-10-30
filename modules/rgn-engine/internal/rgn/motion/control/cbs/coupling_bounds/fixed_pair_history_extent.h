#pragma once
#include <rgn/motion/control/cbs/coupling_bounds/history_extent_contract.h>

#include <cstdint>
#include <limits>
namespace rgn::coordination_detail {
struct CbsFixedPairHistoryExtent {
    static constexpr std::size_t minimumRecords = std::numeric_limits<std::uint64_t>::digits;
    std::size_t
    operator()(std::size_t total, std::size_t prefix, std::size_t record) const noexcept {
        if (total < prefix || !record)
            return 0;
        return (total - prefix) / record >= minimumRecords ? minimumRecords : 0;
    }
};
static_assert(CbsPairHistoryExtent<CbsFixedPairHistoryExtent>);
} // namespace rgn::coordination_detail
