#pragma once
#include <rgn/motion/control/cbs/pair_matching/matching_contract.h>
#include <rgn/planning/core/query_failure.h>

#include <cmath>
#include <memory_resource>
#include <vector>
namespace rgn::coordination_detail {
// Immutable pre-extraction regression oracle (test only).
// Fixed context order, first positive admissible pair per unused agent.
// Pair certification/normalization is a separate borrowed port. No physical
// algorithm or route-support logic belongs to the matching traversal.
struct CbsLegacyPairMatchingReference {
    template <class Context, class Node, CbsMatchingPairOracle Oracle>
    CbsPairMatchingResult
    operator()(Context& context, Node& node, const Oracle& certificate) const {
        std::pmr::vector<bool> used(context.count, false, context.memory);
        double bound = node.cost;
        for (std::size_t a = 0; a < context.count; ++a) {
            if (used[a])
                continue;
            for (std::size_t b = a + 1; b < context.count; ++b) {
                context.expand();
                if (used[b] || !context.conflict(a, node.options[a], b, node.options[b]))
                    continue;
                const double current =
                    context.cost(a, node.options[a]) + context.cost(b, node.options[b]);
                const auto pair = certificate(a, b, current);
                if (!pair.lowerBound)
                    return {std::nullopt, pair.normalized};
                if (pair.normalized)
                    return {node.cost, true};
                if (*pair.lowerBound > current) {
                    bound += *pair.lowerBound - current;
                    if (!std::isfinite(bound))
                        throw query_detail::QueryFailure(PathStatus::budgetExceeded);
                    used[a] = true;
                    used[b] = true;
                    break;
                }
            }
        }
        return {bound, false};
    }
};
} // namespace rgn::coordination_detail
