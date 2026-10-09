#pragma once
#include <rgn/motion/control/cbs/coupling_bounds/first_positive_disjoint_groups.h>
#include <rgn/motion/control/cbs/coupling_bounds/native_objective_sum.h>
#include <rgn/motion/control/cbs/pair_matching/physical_pair_work.h>
#include <rgn/motion/control/cbs/pair_matching/work_eligibility_contract.h>

#include <cstddef>
#include <iostream>
#include <optional>
#include <stdexcept>

#include "cbs_disjoint_group_fixture.h"
#include "cbs_pair_matching_fixture.h"
namespace cbs_test::pair_work_eligibility {
using namespace rgn::coordination_detail;
struct Forwarded {
    template <class Context, class Node>
    bool operator()(Context& context, const Node& node, std::size_t a, std::size_t b) const {
        return CbsPhysicalPairWorkEligibility{}(context, node, a, b);
    }
};
struct Decline {
    template <class Context, class Node>
    bool operator()(Context&, const Node&, std::size_t, std::size_t) const {
        return false;
    }
};
struct Mutable {
    bool operator()(pair_matching::Context&, const pair_matching::Node&, std::size_t, std::size_t);
};
struct Wrong {
    int
    operator()(pair_matching::Context&, const pair_matching::Node&, std::size_t, std::size_t) const;
};
struct MutatesNode {
    bool operator()(pair_matching::Context&, pair_matching::Node&, std::size_t, std::size_t) const;
};
static_assert(!CbsPairWorkEligibility<Mutable, pair_matching::Context, pair_matching::Node>);
static_assert(!CbsPairWorkEligibility<Wrong, pair_matching::Context, pair_matching::Node>);
static_assert(!CbsPairWorkEligibility<MutatesNode, pair_matching::Context, pair_matching::Node>);
static_assert(CbsPairWorkEligibility<Forwarded, pair_matching::Context, pair_matching::Node>);
static_assert(CbsPairWorkEligibility<Decline, pair_matching::Context, pair_matching::Node>);

struct OptionalContact {
    std::optional<double> contact;
    template <class Option>
    std::optional<double> conflict(std::size_t, Option, std::size_t, Option) const {
        return contact;
    }
};
inline void optionalContacts() {
    pair_matching::Node node;
    node.options.resize(2);
    for (const auto value :
         {std::optional<double>{}, std::optional<double>{0.}, std::optional<double>{1.}}) {
        OptionalContact context{value};
        if (CbsPhysicalPairWorkEligibility{}(context, node, 0, 1) != value.has_value())
            throw std::runtime_error("physical work lost the optional zero-time contact");
    }
    std::cout << "work_eligibility_optional_contacts=3\n";
}

template <class Eligibility>
struct Composition {
    std::size_t mode{};
    template <class Context, class Node, class Oracle>
    CbsPairMatchingResult operator()(Context& context, Node& node, const Oracle& oracle) const {
        CbsNativeGroupObjectiveSum sum(node.cost);
        return CbsFirstPositiveDisjointGroups{}(
            context, node, oracle, disjoint_groups::Selector{mode}, sum, Eligibility{});
    }
};

inline void declines() {
    std::size_t cases{};
    for (std::size_t count : {0U, 1U, 2U, 8U, 24U, 64U})
        for (std::size_t seed : {0U, 3U, 7U, 17U}) {
            const auto result = pair_matching::run(
                Composition<Decline>{}, count, seed, 0, 10000, rgn::PathStatus::budgetExceeded);
            if (result.bound != result.nodeCost || result.calls != 0 || result.normalized
                || result.work != count * (count ? count - 1 : 0) / 2)
                throw std::runtime_error("declined work changed the bound or pair admissions");
            for (const auto& event : result.trace)
                if (event.kind != 0)
                    throw std::runtime_error("metadata decline queried geometry/cost/oracle");
            ++cases;
        }
    std::cout << "work_eligibility_declines=" << cases << " structural_refusals=3\n";
}
inline void verify() {
    optionalContacts();
    for (std::size_t mode : {0U, 1U, 2U, 3U, 4U, 5U})
        pair_matching::equivalence(disjoint_groups::Composition<disjoint_groups::Selector>{{mode}},
                                   Composition<Forwarded>{mode});
    declines();
}
} // namespace cbs_test::pair_work_eligibility
