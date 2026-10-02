#pragma once
#include <beyond_the_stars/motion/control/reservation_departure_options.h>
#include <beyond_the_stars/planning/coordination/cbs_frontier.h>
#include <beyond_the_stars/planning/core/query_failure.h>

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

namespace beyond_the_stars::coordination_detail {
using CbsOption = motion_detail::ReservationDepartureOption;
struct CbsFixedOccupancy {
    std::size_t agent{};
    CbsOption option;
};
// Constraints belong to the selected domain; the search only compares immutable keys.
template <class State>
struct CbsSearchNode {
    explicit CbsSearchNode(std::pmr::memory_resource* memory)
        : options(memory), constraints(memory) {}
    std::pmr::vector<CbsOption> options;
    State constraints;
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
// Borrowed services share geometry, option ordering, objective and accounting. No domain state
// or domain selection belongs here. Callback types avoid unaccounted std::function allocations.
template <class Earliest, class Conflict, class Cost, class Expand, class Validate>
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
// lowerBound is deterministic for State+options, admissible, and equals the actual cost
// on conflict-free leaves. These properties permit immutable-key deduplication and stopping
// at the first goal without reopening previously admitted states.
template <class Domain, class Context>
concept ReservationCbsDomain =
    requires(Domain& domain, Context& context, CbsSearchNode<typename Domain::State>& node) {
        { domain.initialize(context, node) } -> std::same_as<void>;
        { domain.lowerBound(context, node) } -> std::same_as<std::optional<double>>;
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
template <class Node>
struct CbsNodeGreater {
    bool operator()(const std::shared_ptr<Node>& a, const std::shared_ptr<Node>& b) const {
        return a->lowerBound != b->lowerBound ? a->lowerBound > b->lowerBound
               : a->cost != b->cost           ? a->cost < b->cost
                                              : a->serial > b->serial;
    }
};
// The single best-first loop owns admission, deduplication, tie ordering and result selection.
// Both domains provide lower-bound optima and disjoint exhaustive conflict partitions.
template <class Context, class Domain>
    requires ReservationCbsDomain<Domain, Context>
CbsSearchResult searchReservationCbs(Context& context, Domain& domain) {
    using Node = CbsSearchNode<typename Domain::State>;
    CbsSearchResult result(context.memory);
    CbsFrontier<std::shared_ptr<Node>,
                std::shared_ptr<Node>,
                CbsNodeGreater<Node>,
                CbsNodeLess<Node>>
        frontier(context.maximumNodes, context.admitted, context.memory);
    auto root = context.template makeNode<Node>();
    root->options.reserve(context.count);
    for (std::size_t a = 0; a < context.count; ++a) {
        const auto option =
            context.earliest(a, std::nullopt, std::span<const CbsFixedOccupancy>{}, std::nullopt);
        if (!option)
            return result;
        root->options.push_back(*option);
    }
    context.assignCost(*root);
    domain.initialize(context, *root);
    const auto initialBound = domain.lowerBound(context, *root);
    if (!initialBound)
        return result;
    if (!std::isfinite(*initialBound) || *initialBound < root->cost)
        throw query_detail::QueryFailure(PathStatus::budgetExceeded);
    root->lowerBound = *initialBound;
    frontier.admit(root);
    frontier.push(std::move(root));
    while (!frontier.empty()) {
        context.expand();
        auto node = frontier.pop();
        context.validate(node->options);
        std::optional<std::pair<std::size_t, std::size_t>> conflict;
        for (std::size_t a = 0; a < context.count && !conflict; ++a)
            for (std::size_t b = a + 1; b < context.count; ++b)
                if (context.conflict(a, node->options[a], b, node->options[b])) {
                    conflict = {a, b};
                    break;
                }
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
            if (child) {
                const auto bound = domain.lowerBound(context, *child);
                if (!bound)
                    continue;
                if (!std::isfinite(*bound) || *bound < child->cost)
                    throw query_detail::QueryFailure(PathStatus::budgetExceeded);
                child->lowerBound = *bound;
                if (!frontier.admit(child))
                    continue;
                child->serial = context.admitted;
                frontier.push(std::move(child));
            }
    }
    return result;
}
} // namespace beyond_the_stars::coordination_detail
