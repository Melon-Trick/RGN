#pragma once
#include <rgn/motion/control/cbs/coupling_bounds/disjoint_group_contract.h>
#include <rgn/motion/control/cbs/pair_matching/retained_matching_pair_contract.h>

#include <algorithm>
#include <cstddef>
namespace rgn::coordination_detail {
struct CbsPositiveTriangleEdge {
    CbsGroupSelectionState state{CbsGroupSelectionState::absent};
    double lower{};
    bool normalized{};
};
// Shared canonical pair admission and the existing physical certificate port.
// Clear/nonpositive means no triangle edge, absent lower means proved infeasible.
template <class Context, class Node, CbsRetainedMatchingPairOracle Oracle>
CbsPositiveTriangleEdge cbsPositiveTriangleEdge(
    Context& context, Node&, const Oracle& oracle, std::size_t a, std::size_t b, double current) {
    context.expand();
    if (b < a)
        std::swap(a, b);
    const auto saved = oracle.retained(a, b, current);
    if (!saved)
        return {};
    const auto pair = *saved;
    if (!pair.lowerBound)
        return {CbsGroupSelectionState::infeasible, 0, pair.normalized};
    if (pair.normalized)
        return {CbsGroupSelectionState::normalized, 0, true};
    if (*pair.lowerBound <= current)
        return {};
    return {CbsGroupSelectionState::ready, *pair.lowerBound, false};
}
} // namespace rgn::coordination_detail
