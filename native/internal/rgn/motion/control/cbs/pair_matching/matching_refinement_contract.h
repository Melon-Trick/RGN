#pragma once
#include <rgn/motion/control/cbs/pair_matching/matching_contract.h>
namespace rgn::coordination_detail {
// Optional synchronous enhancement of a complete fold on the same unadmitted
// snapshot. Never decrease its lower bound or normalize. Unsupported capability
// returns the reference. Paid complete noPath may certify infeasibility; unknown
// cannot. Scratch is destroyed before return; no retained callback or new solve.
template <class Policy,
          class Matching,
          class Context,
          class Node,
          class Owner,
          class Query,
          class Retained>
concept CbsMatchingRefinement = requires(const Policy& policy,
                                         const Matching& matching,
                                         bool opportunity,
                                         CbsPairMatchingResult original,
                                         Context& context,
                                         Node& node,
                                         Owner& owner,
                                         const Query& query,
                                         const Retained& retained) {
    {
        policy(matching, opportunity, original, context, node, owner, query, retained)
    } -> std::same_as<CbsPairMatchingResult>;
};
} // namespace rgn::coordination_detail
