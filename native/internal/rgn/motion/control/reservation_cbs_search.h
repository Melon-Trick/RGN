#pragma once
#include <rgn/motion/control/cbs/canonical_search_key.h>
#include <rgn/motion/control/cbs/inherited_lower_bound.h>
#include <rgn/motion/control/cbs/node_retention.h>
#include <rgn/motion/control/cbs/search/exact_order.h>
#include <rgn/motion/control/reservation_cbs_conflict_selection.h>
#include <rgn/motion/control/reservation_cbs_departure.h>
#include <rgn/motion/control/reservation_cbs_occupancy.h>
#include <rgn/motion/control/reservation_cbs_retention_contract.h>
#include <rgn/motion/control/reservation_cbs_search_admission.h>
#include <rgn/planning/coordination/cbs_frontier.h>
#include <rgn/planning/coordination/frontier/binary_heap_factory.h>
#include <rgn/planning/coordination/frontier/search_factory_contract.h>
#include <rgn/planning/core/query_failure.h>

#include <array>
#include <cassert>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <memory>
#include <memory_resource>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace rgn::coordination_detail {
using CbsOption = motion_detail::ReservationDepartureOption;
// Constraints belong to the selected domain; the search only compares immutable
// keys.
template <class State>
struct CbsSearchNode : CbsCanonicalSearchKey<State, CbsOption> {
    using CanonicalKey = CbsCanonicalSearchKey<State, CbsOption>;
    explicit CbsSearchNode(std::pmr::memory_resource* memory) : CanonicalKey(memory) {}
    double cost{}, lowerBound{};
    std::size_t serial{};
};
enum class CbsBranchStatus {
    deadEnd,
    children,
    restartGeneral
};
template <class Node>
struct CbsBranches {
    CbsBranchStatus status{CbsBranchStatus::deadEnd};
    std::array<std::shared_ptr<Node>, 2> children;
    void add(std::shared_ptr<Node> child) {
        assert(child && !children[1] && "CBS partitions have at most two children");
        children[children[0] ? 1 : 0] = std::move(child);
        status = CbsBranchStatus::children;
    }
};
// Borrowed services share geometry, option ordering, objective and accounting.
// No domain state or domain selection belongs here. Callback types avoid
// unaccounted std::function allocations.
template <CbsDepartureOracle Earliest,
          CbsPairConflictOracle Conflict,
          CbsArrivalObjective Cost,
          CbsWorkAdmission Expand,
          CbsNodeAdmission Validate>
struct CbsSearchContext {
    std::size_t count, maximumNodes;
    std::size_t& admitted;
    std::pmr::memory_resource* memory;
    Earliest earliest;
    Conflict conflict;
    Cost cost;
    Expand expand;
    Validate validate;
    template <class Predicate>
    auto withConflict(Predicate predicate) const {
        return CbsSearchContext<Earliest, Predicate, Cost, Expand, Validate>{
            count, maximumNodes, admitted, memory, earliest, predicate, cost, expand, validate};
    }
    template <class Node>
    std::shared_ptr<Node> makeNode() const {
        return std::allocate_shared<Node>(std::pmr::polymorphic_allocator<Node>(memory), memory);
    }
    template <class Node>
    std::shared_ptr<Node> clone(const Node& parent) const {
        auto child = makeNode<Node>();
        child->options = parent.options;
        child->constraints = parent.constraints;
        return child;
    }
    template <class Node>
    void assignCost(Node& node) const {
        node.cost = 0;
        for (std::size_t a = 0; a < count; ++a) {
            node.cost += cost(a, node.options[a]);
            if (!std::isfinite(node.cost))
                throw query_detail::QueryFailure(PathStatus::budgetExceeded);
        }
    }
};
// The domain prepares only unadmitted nodes and may strictly shrink route masks
// using complete exclusion proofs. Unknown evidence keeps every possible route.
// Keys/options are frozen on admission; preparation preserves all feasible
// leaves, returns an admissible estimate, and equals the actual cost on
// conflict-free leaves. Splits are disjoint exhaustive subsets of the parent's
// feasible set; restartGeneral starts a fresh domain instead. Search may
// inherit an admissible ancestor floor before insertion. Such priorities can
// differ by path, but canonical State+options still have the same descendants.
// Retaining one representative preserves their feasible leaves; admissible
// immutable priorities and exact goal costs permit stopping at the first goal
// without reopening.
template <class Domain, class Context>
concept ReservationCbsDomain =
    requires(Domain& domain, Context& context, CbsSearchNode<typename Domain::State>& node) {
        { domain.initialize(context, node) } -> std::same_as<void>;
        { domain.prepare(context, node) } -> std::same_as<std::optional<double>>;
        {
            domain.split(context, node, std::size_t{}, std::size_t{})
        } -> std::same_as<CbsBranches<CbsSearchNode<typename Domain::State>>>;
    };
enum class CbsSearchStatus {
    exhausted,
    success,
    restartGeneral
};
struct CbsSearchResult {
    explicit CbsSearchResult(std::pmr::memory_resource* memory) : options(memory) {}
    CbsSearchStatus status{CbsSearchStatus::exhausted};
    std::pmr::vector<CbsOption> options;
    double cost{};
};
template <class Node>
struct CbsNodeLess {
    bool operator()(const std::shared_ptr<Node>& a, const std::shared_ptr<Node>& b) const {
        if (a->constraints != b->constraints)
            return a->constraints < b->constraints;
        return a->options < b->options;
    }
};
// Common admission of the domain's estimate, for roots and children alike. The
// domain owns admissibility; this boundary rejects absent, nonfinite or
// sub-objective estimates before the frontier can retain a node. No allocation
// or policy selection belongs here.
template <class Context, class Domain, class Node>
bool assignCbsLowerBound(Context& context, Domain& domain, Node& node) {
    const auto bound = domain.prepare(context, node);
    if (!bound)
        return false;
    if (!std::isfinite(*bound) || *bound < node.cost)
        throw query_detail::QueryFailure(PathStatus::budgetExceeded);
    node.lowerBound = *bound;
    return true;
}
// The single best-first loop owns admission, deduplication, tie ordering and
// result selection. Both domains provide lower-bound optima and disjoint
// exhaustive conflict partitions.
// Root preparation has one ownership boundary: query-local node, earliest
// options and objective precede domain initialization/lower-bound admission.
// Absence releases the node without canonical admission or publication.
template <class Context, class Domain>
auto prepareCbsSearchRoot(Context& context, Domain& domain) {
    using Node = CbsSearchNode<typename Domain::State>;
    auto root = context.template makeNode<Node>();
    root->options.reserve(context.count);
    for (std::size_t actor = 0; actor < context.count; ++actor) {
        const auto option = context.earliest(
            actor, std::nullopt, std::span<const CbsFixedOccupancy>{}, std::nullopt);
        if (!option)
            return std::shared_ptr<Node>{};
        root->options.push_back(*option);
    }
    context.assignCost(*root);
    domain.initialize(context, *root);
    if (!assignCbsLowerBound(context, domain, *root))
        return std::shared_ptr<Node>{};
    return root;
}
// A non-null, unadmitted child receives the shared domain/ancestor bound before
// its canonical key is frozen. Duplicate/absent children keep their caller's
// ownership; an admitted child transfers exactly once to the Open owner.
template <class Context, class Domain, class Frontier, class Node>
void admitCbsSearchChild(Context& context,
                         Domain& domain,
                         Frontier& frontier,
                         const Node& parent,
                         std::shared_ptr<Node>& child) {
    if (!assignCbsLowerBound(context, domain, *child))
        return;
    child->lowerBound = CbsInheritedLowerBound::combine(child->lowerBound, parent.lowerBound);
    if (!frontier.admit(child))
        return;
    child->serial = context.admitted;
    frontier.push(std::move(child));
}

template <class Context,
          class Domain,
          class Selector,
          class Retention = CbsDefaultNodeRetention,
          class OpenFactory = CbsBinaryHeapOpenFactory>
    requires ReservationCbsDomain<Domain, Context>
             && ReservationCbsConflictSelector<Selector, Context>
CbsSearchResult searchReservationCbs(Context& context,
                                     Domain& domain,
                                     const Selector& selector,
                                     const Retention& retention = {},
                                     const OpenFactory& openPolicy = {}) {
    using Node = CbsSearchNode<typename Domain::State>;
    using Key = typename Node::CanonicalKey;
    CbsSearchResult result(context.memory);
    static_assert(CbsSearchOpenFactory<OpenFactory, std::shared_ptr<Node>, CbsNodeGreater<Node>>);
    auto openFactory = openPolicy.template bind<std::shared_ptr<Node>, CbsNodeGreater<Node>>();
    using Open = typename decltype(openFactory)::Open;
    CbsFrontier<std::shared_ptr<Node>,
                std::shared_ptr<const Key>,
                CbsNodeGreater<Node>,
                CbsNodeLess<const Key>,
                Open>
        frontier(context.maximumNodes, context.admitted, context.memory, openFactory);
    auto root = prepareCbsSearchRoot(context, domain);
    if (!root)
        return result;
    frontier.admit(root);
    frontier.push(std::move(root));
    while (!frontier.empty()) {
        context.expand();
        auto node = frontier.pop();
        context.validate(node->options);
        const auto conflict = selector.select(context, node->options);
        if (!conflict) {
            result.status = CbsSearchStatus::success;
            result.options = node->options;
            result.cost = node->cost;
            return result;
        }
        auto branches = domain.split(context, *node, conflict->first, conflict->second);
        if (branches.status == CbsBranchStatus::restartGeneral) {
            result.status = CbsSearchStatus::restartGeneral;
            return result;
        }
        for (auto& child : branches.children)
            if (child)
                admitCbsSearchChild(context, domain, frontier, *node, child);
        static_assert(CbsExpandedNodeRetention<Retention, Context, decltype(frontier), Node>);
        static_cast<void>(retention(context, frontier, node));
    }
    return result;
}
} // namespace rgn::coordination_detail
