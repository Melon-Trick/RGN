#pragma once
#include <rgn/motion/control/reservation_cbs_retention_contract.h>
namespace rgn::coordination_detail {
struct CbsWholeNodeRetention {
    template <class Context, class Frontier, class Node>
    CbsNodeRetentionResult operator()(Context&, Frontier&, std::shared_ptr<Node>&) const noexcept {
        return CbsNodeRetentionResult::whole;
    }
};
} // namespace rgn::coordination_detail
