#pragma once
#include <rgn/motion/control/cbs/pair_matching/work_eligibility_contract.h>
namespace rgn::coordination_detail {
struct CbsPhysicalPairWorkEligibility {
    template <class Context, class Node>
    bool operator()(Context& context, const Node& node, std::size_t a, std::size_t b) const {
        return bool(context.conflict(a, node.options[a], b, node.options[b]));
    }
};
} // namespace rgn::coordination_detail
