#pragma once
#include <rgn/motion/control/cbs/coupling_bounds/first_positive_disjoint_groups.h>
#include <rgn/motion/control/cbs/coupling_bounds/native_objective_sum.h>
#include <rgn/motion/control/cbs/coupling_bounds/disjoint_group_contract.h>
#include <rgn/planning/core/query_failure.h>

#include <array>
#include <climits>
#include <cstddef>
#include <iostream>
#include <stdexcept>
#include <string_view>
#include <vector>

#include "cbs_pair_matching_fixture.h"
namespace cbs_test::disjoint_groups {
using namespace rgn::coordination_detail;
struct Selector {
    std::size_t mode;
    template <class Context, class Node, class Oracle, class Used>
    CbsGroupSelection operator()(
        Context& context, Node& node, const Oracle&, CbsPositivePair pair, const Used& used) const {
        if (mode == 2) {
            node.cost += 3;
            return {CbsGroupSelectionState::normalized, {}, true};
        }
        if (mode == 3 || mode == 4)
            return {CbsGroupSelectionState::infeasible, {}, mode == 4};
        if (mode == 5)
            return {};
        CbsDisjointGroup group{pair.lowerBound - pair.current, std::nullopt};
        if (mode == 1)
            group.additional[0] = unused(context, pair, used);
        if (mode == 6)
            group.additional[0] = context.count;
        if (mode == 7)
            group.additional[0] = pair.first;
        if (mode == 8)
            group.additional[0] = pair.second;
        if (mode == 9 && used(0))
            group.additional[0] = 0;
        if (mode == 10)
            throw std::runtime_error("group host failure");
        return {CbsGroupSelectionState::ready, group, false};
    }

private:
    template <class Context, class Used>
    static std::optional<std::size_t>
    unused(Context& context, CbsPositivePair pair, const Used& used) {
        for (std::size_t agent = 0; agent < context.count; ++agent) {
            context.expand();
            if (agent != pair.first && agent != pair.second && !used(agent))
                return agent;
        }
        return std::nullopt;
    }
};
struct ForwardedSelector {
    std::size_t mode;
    template <class Context, class Node, class Oracle, class Used>
    CbsGroupSelection operator()(Context& context,
                                 Node& node,
                                 const Oracle& oracle,
                                 CbsPositivePair pair,
                                 const Used& used) const {
        return Selector{mode}(context, node, oracle, pair, used);
    }
};
class ForwardedObjective {
public:
    explicit ForwardedObjective(double cost) : sum_(cost) {}
    void add(CbsDisjointGroup group) {
        sum_.add(group);
    }
    double value() const {
        return sum_.value();
    }

private:
    CbsNativeGroupObjectiveSum sum_;
};
static_assert(CbsDisjointGroupObjective<ForwardedObjective>);
template <class Selection, class Objective = CbsNativeGroupObjectiveSum>
struct Composition {
    Selection select;
    template <class Context, class Node, class Oracle>
    CbsPairMatchingResult operator()(Context& context, Node& node, const Oracle& oracle) const {
        Objective sum(node.cost);
        static_assert(CbsDisjointGroupTraversal<CbsFirstPositiveDisjointGroups,
                                                Context,
                                                Node,
                                                Oracle,
                                                Selection,
                                                Objective>);
        return CbsFirstPositiveDisjointGroups{}(context, node, oracle, select, sum);
    }
};
inline void verifySelection(std::size_t mode) {
    const Composition<Selector> direct{{mode}};
    const Composition<ForwardedSelector, ForwardedObjective> forwarded{{mode}};
    pair_matching::equivalence(direct, forwarded);
    // Consuming a third agent changes packing, but every gain in this fixture
    // is still only the original pair's gain. The independent matching envelope
    // therefore remains valid; this is not a triangle lower-bound certificate.
    if (mode <= 1) {
        pair_matching::verify(direct);
        pair_matching::verify(forwarded);
    }
    const auto result = pair_matching::run(direct, 8, 0, 0, 10000, rgn::PathStatus::budgetExceeded);
    if (mode == 2 && (!result.normalized || result.bound != result.nodeCost || result.calls != 1))
        throw std::runtime_error("group normalization failed to stop before further queries");
    if ((mode == 3 || mode == 4)
        && (result.bound || result.normalized != (mode == 4) || result.calls != 1))
        throw std::runtime_error("group infeasibility lost its normalization state");
    if (mode == 5 && (result.bound != result.nodeCost || result.normalized || result.calls <= 1))
        throw std::runtime_error("absent group failed to continue traversal");
}
inline void invalidMembership() {
    std::size_t cases{};
    for (std::size_t mode : {6U, 7U, 8U, 9U})
        for (std::size_t count : {8U, 24U})
            for (std::size_t seed : {0U, 3U, 7U, 17U}) {
                const auto result = pair_matching::run(Composition<Selector>{{mode}},
                                                       count,
                                                       seed,
                                                       0,
                                                       10000,
                                                       rgn::PathStatus::budgetExceeded);
                if (result.status != rgn::PathStatus::invalidRequest)
                    throw std::runtime_error("invalid group membership was accepted");
                ++cases;
            }
    std::cout << "group_invalid_memberships=" << cases << '\n';
}
inline void exceptionalOwnership() {
    difference_bounds::BoundedMemory memory(4096);
    pair_matching::Context context{3, &memory, {}, 0, 10000, 0, rgn::PathStatus::budgetExceeded};
    pair_matching::Node node{{{0, 0}, {0, 0}, {0, 0}}, 6};
    const auto oracle = [](std::size_t, std::size_t, double current) {
        return CbsMatchingPairCertificate{current + 1, false};
    };
    bool refused{};
    try {
        Composition<Selector>{{10}}(context, node, oracle);
    } catch (const std::runtime_error& error) {
        refused = std::string_view(error.what()) == "group host failure";
    }
    if (!refused || memory.liveBytes())
        throw std::runtime_error("group host failure retained query scratch");
    std::cout << "group_host_exception_ownership=1\n";
}
inline void pmrAdmission() {
    std::size_t cases{};
    for (std::size_t count : {0U, 1U, 2U, 3U, 8U, 24U}) {
        const auto expected = std::vector<bool>(count).capacity() / CHAR_BIT;
        for (std::size_t mode : {0U, 1U, 2U, 3U, 4U, 5U})
            for (std::size_t bytes : std::array<std::size_t, 4>{
                     0, expected ? expected - 1 : 0, expected, expected + 1}) {
                const auto a = pair_matching::run(Composition<Selector>{{mode}},
                                                  count,
                                                  7,
                                                  0,
                                                  10000,
                                                  rgn::PathStatus::budgetExceeded,
                                                  bytes);
                const auto b =
                    pair_matching::run(Composition<ForwardedSelector, ForwardedObjective>{{mode}},
                                       count,
                                       7,
                                       0,
                                       10000,
                                       rgn::PathStatus::budgetExceeded,
                                       bytes);
                if (a != b || a.allocationRefused != (bytes < expected)
                    || (a.allocationRefused && (a.work || a.calls || a.bytes)))
                    throw std::runtime_error(
                        "group allocation admission changed callbacks or ownership");
                ++cases;
            }
    }
    std::cout << "group_pmr_cases=" << cases << '\n';
}
inline void substitutions() {
    for (std::size_t mode : {0U, 1U, 2U, 3U, 4U, 5U})
        verifySelection(mode);
    pair_matching::equivalence(rgn::coordination_detail::CbsLegacyPairMatchingReference{},
                               Composition<Selector>{{0}});
    invalidMembership();
    exceptionalOwnership();
    pmrAdmission();
}
} // namespace cbs_test::disjoint_groups
