#pragma once
#include <rgn/motion/control/cbs/pair_matching/physical_pair_work.h>
#include <rgn/motion/control/cbs/coupling_bounds/disjoint_group_contract.h>
#include <rgn/planning/core/query_failure.h>

#include <memory_resource>
#include <vector>
namespace rgn::coordination_detail {
struct CbsFirstPositiveDisjointGroups {
    template <class Context,
              class Node,
              CbsMatchingPairOracle Oracle,
              class Selector,
              CbsDisjointGroupObjective Accumulator,
              CbsPairWorkEligibility<Context, Node> Eligibility = CbsPhysicalPairWorkEligibility>
    CbsPairMatchingResult operator()(Context& context,
                                     Node& node,
                                     const Oracle& certificate,
                                     const Selector& select,
                                     Accumulator& sum,
                                     const Eligibility& eligible = {}) const {
        std::pmr::vector<bool> used(context.count, false, context.memory);
        for (std::size_t a = 0; a < context.count; ++a) {
            if (used[a])
                continue;
            const auto choice = firstGroup(context, node, certificate, select, used, a, eligible);
            if (choice.state == CbsGroupSelectionState::infeasible)
                return {std::nullopt, choice.normalized};
            if (choice.state == CbsGroupSelectionState::normalized)
                return {node.cost, true};
            if (choice.state == CbsGroupSelectionState::ready) {
                sum.add(choice.group);
                used[a] = true;
                // firstGroup records the selected second agent before returning.
                for (const auto additional : choice.group.additional)
                    if (additional)
                        used[*additional] = true;
            }
        }
        return {sum.value(), false};
    }

private:
    template <class Context, class Node, class Oracle, class Selector, class Eligibility>
    static CbsGroupSelection firstGroup(Context& context,
                                        Node& node,
                                        const Oracle& certificate,
                                        const Selector& select,
                                        std::pmr::vector<bool>& used,
                                        std::size_t a,
                                        const Eligibility& eligible) {
        const auto occupied = [&](std::size_t agent) { return bool(used[agent]); };
        static_assert(
            CbsDisjointGroupSelection<Selector, Context, Node, Oracle, decltype(occupied)>);
        for (std::size_t b = a + 1; b < context.count; ++b) {
            context.expand();
            if (used[b] || !eligible(context, node, a, b))
                continue;
            const double current =
                context.cost(a, node.options[a]) + context.cost(b, node.options[b]);
            const auto pair = certificate(a, b, current);
            if (!pair.lowerBound)
                return {CbsGroupSelectionState::infeasible, {}, pair.normalized};
            if (pair.normalized)
                return {CbsGroupSelectionState::normalized, {}, true};
            if (*pair.lowerBound > current) {
                auto choice =
                    select(context, node, certificate, {a, b, current, *pair.lowerBound}, occupied);
                if (choice.state == CbsGroupSelectionState::ready) {
                    validateAdditional(choice.group.additional, used, a, b);
                    used[b] = true;
                }
                if (choice.state != CbsGroupSelectionState::absent)
                    return choice;
            }
        }
        return {};
    }
    static void validateAdditional(const std::array<std::optional<std::size_t>, 2>& members,
                                   const std::pmr::vector<bool>& used,
                                   std::size_t a,
                                   std::size_t b) {
        for (const auto additional : members)
            if (additional
                && (*additional >= used.size() || *additional == a || *additional == b
                    || used[*additional]))
                throw query_detail::QueryFailure(PathStatus::invalidRequest);
        for (std::size_t i = 0; i < members.size(); ++i)
            for (std::size_t j = i + 1; j < members.size(); ++j)
                if (members[i] && members[i] == members[j])
                    throw query_detail::QueryFailure(PathStatus::invalidRequest);
    }
};
} // namespace rgn::coordination_detail
