#pragma once
#include <rgn/motion/control/cbs/search/contract.h>
#include <rgn/motion/control/cbs/search/factor_bound.h>
#include <rgn/motion/control/cbs/search/kernel.h>
#include <rgn/planning/coordination/frontier/open_contract.h>
#include <rgn/planning/core/query_failure.h>

#include <algorithm>
#include <cassert>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <limits>
#include <memory_resource>
#include <optional>
#include <utility>
#include <vector>

namespace rgn::coordination_detail {
// Independent implementation of EES guidance: running one-step cost/distance
// errors estimate remaining cost. Estimates never replace the admissible floor.
// Uninformative/divergent observations fall back to that floor; arithmetic
// saturates rather than turning a heuristic into a feasibility refusal.
class CbsEesErrors final {
public:
    double estimate(const CbsNodeObservation& node) const noexcept {
        const long double denominator = 1.L - distanceError_;
        if (!samples_ || denominator <= 0)
            return node.lowerBound;
        const long double value =
            node.cost + static_cast<long double>(node.assessment.count) * costError_ / denominator;
        return static_cast<double>(
            std::clamp(value,
                       static_cast<long double>(node.lowerBound),
                       static_cast<long double>(std::numeric_limits<double>::max())));
    }
    void observe(const CbsNodeObservation& parent, const CbsNodeObservation& child) noexcept {
        if (samples_ == std::numeric_limits<std::size_t>::max())
            return;
        const auto weight = 1.L / static_cast<long double>(++samples_);
        const long double cost = std::max(0.L, static_cast<long double>(child.cost) - parent.cost);
        const long double distance = 1.L + static_cast<long double>(child.assessment.count)
                                     - static_cast<long double>(parent.assessment.count);
        costError_ += (cost - costError_) * weight;
        distanceError_ += (distance - distanceError_) * weight;
    }

private:
    std::size_t samples_{};
    long double costError_{}, distanceError_{};
};
template <class Model>
concept CbsEesEstimateModel = requires(Model& model,
                                       const Model& view,
                                       const CbsNodeObservation& parent,
                                       const CbsNodeObservation& child) {
    { view.estimate(parent) } -> std::same_as<double>;
    { model.observe(parent, child) } noexcept -> std::same_as<void>;
};

// One PMR owner represents CLEANUP (floor), OPEN (estimate) and FOCAL
// (distance within estimated ceiling). Three scans, O(frontier) selection,
// O(frontier) storage; no duplicated node/index pools or fields in exact nodes.
// Scores are frozen on insertion. Learning affects future children, never
// mutates canonical keys or comparator state of already inserted entries.
template <class Node, CbsEesEstimateModel Model = CbsEesErrors>
class CbsEesOpen final {
public:
    using Observation = CbsNodeObservation;
    CbsEesOpen(std::pmr::memory_resource* memory, CbsFocalFactorBound ceiling, Model model = {})
        : nodes_(memory), ceiling_(ceiling), model_(std::move(model)) {}
    ~CbsEesOpen() = default;
    CbsEesOpen(const CbsEesOpen&) = delete;
    CbsEesOpen& operator=(const CbsEesOpen&) = delete;
    CbsEesOpen(CbsEesOpen&&) = delete;
    CbsEesOpen& operator=(CbsEesOpen&&) = delete;
    void push(Node node, Observation observation) {
        if (!std::isfinite(observation.cost) || observation.cost < 0
            || !std::isfinite(observation.lowerBound) || observation.lowerBound < observation.cost
            || observation.cost != node->cost || observation.lowerBound != node->lowerBound
            || observation.assessment.conflict.has_value() != (observation.assessment.count != 0))
            throw query_detail::QueryFailure(PathStatus::invalidRequest);
        const auto estimate = model_.estimate(observation);
        if (!std::isfinite(estimate) || estimate < observation.lowerBound)
            throw query_detail::QueryFailure(PathStatus::invalidRequest);
        nodes_.push_back({std::move(node), observation, estimate});
        if (selected_ && (!child_ || preferableChild(nodes_.back(), *child_)))
            child_ = Scored{observation, estimate};
    }
    Node pop() {
        assert(!nodes_.empty());
        const auto cleanup = best([](const Entry& entry) { return entry.observation.lowerBound; });
        const auto open = best([](const Entry& entry) { return entry.estimate; });
        const auto bound = ceiling_(nodes_[cleanup].observation.lowerBound);
        if (!std::isfinite(bound))
            throw query_detail::QueryFailure(PathStatus::budgetExceeded);
        const auto focal = bestFocal(open);
        const auto chosen = nodes_[focal].observation.cost <= bound  ? focal
                            : nodes_[open].observation.cost <= bound ? open
                                                                     : cleanup;
        selected_ = nodes_[chosen].observation;
        child_.reset();
        auto node = std::move(nodes_[chosen].node);
        if (chosen != nodes_.size() - 1)
            nodes_[chosen] = std::move(nodes_.back());
        nodes_.pop_back();
        return node;
    }
    Observation selectedObservation() const {
        assert(selected_);
        return *selected_;
    }
    void finishExpansion() noexcept {
        if (selected_ && child_)
            model_.observe(*selected_, child_->observation);
        selected_.reset();
        child_.reset();
    }
    bool empty() const noexcept {
        return nodes_.empty();
    }
    void clear() noexcept {
        nodes_.clear();
        selected_.reset();
        child_.reset();
    }

private:
    struct Scored {
        Observation observation;
        double estimate;
    };
    struct Entry {
        Node node;
        Observation observation;
        double estimate;
    };
    static bool preferableChild(const Entry& child, const Scored& best) noexcept {
        return child.estimate < best.estimate
               || (child.estimate == best.estimate
                   && child.observation.assessment.count < best.observation.assessment.count);
    }
    template <class Score>
    std::size_t best(const Score& score) const {
        std::size_t selected{};
        for (std::size_t index = 1; index < nodes_.size(); ++index)
            if (score(nodes_[index]) < score(nodes_[selected])
                || (score(nodes_[index]) == score(nodes_[selected])
                    && nodes_[index].node->serial < nodes_[selected].node->serial))
                selected = index;
        return selected;
    }
    std::size_t bestFocal(std::size_t open) const {
        const auto limit = static_cast<long double>(nodes_[open].estimate) * ceiling_.factor();
        auto selected = open; // OPEN's minimum is eligible since factor >= 1.
        for (std::size_t index = 0; index < nodes_.size(); ++index)
            if (nodes_[index].estimate <= limit && preferred(nodes_[index], nodes_[selected]))
                selected = index;
        return selected;
    }
    static bool preferred(const Entry& first, const Entry& second) noexcept {
        if (first.observation.assessment.count != second.observation.assessment.count)
            return first.observation.assessment.count < second.observation.assessment.count;
        if (first.estimate != second.estimate)
            return first.estimate < second.estimate;
        return first.node->serial < second.node->serial;
    }
    std::pmr::vector<Entry> nodes_;
    const CbsFocalFactorBound ceiling_;
    Model model_;
    std::optional<Observation> selected_;
    std::optional<Scored> child_;
};
struct CbsEesOpenFactory {
    CbsFocalFactorBound ceiling;
    template <class Node>
    struct Bound {
        using Open = CbsEesOpen<Node>;
        CbsFocalFactorBound ceiling;
        Open make(std::pmr::memory_resource* memory) const {
            return Open(memory, ceiling);
        }
    };
    template <class Node, class Greater>
    Bound<Node> bind() const {
        return {ceiling};
    }
};
struct CbsEvaluatedSearchLifecycle {
    template <class Context, class Frontier, class Node, class Selector>
        requires CbsCompleteConflictSelector<Selector, Context>
                 && requires(Frontier& frontier,
                             std::shared_ptr<Node> node,
                             CbsNodeObservation observation) {
                        frontier.push(std::move(node), observation);
                    }
    void enqueue(Context& context,
                 Frontier& frontier,
                 std::shared_ptr<Node> node,
                 const Selector& selector) const {
        context.validate(node->options);
        const CbsNodeObservation observation{
            selector.assess(context, node->options), node->cost, node->lowerBound};
        frontier.push(std::move(node), observation);
    }
    template <class Context, class Frontier, class Node, class Selector>
    std::optional<CbsConflict>
    conflict(Context&, Frontier& frontier, const std::shared_ptr<Node>&, const Selector&) const {
        return frontier.selectedObservation().assessment.conflict;
    }
    template <class Frontier>
    void expanded(Frontier& frontier) const noexcept {
        frontier.finishExpansion();
    }
};
// EES guidance adapted to the finite physical catalog, with its exact low-level
// departures and certified goal objective. No external solver/library is used.
struct CbsEesArrivalSearch {
    template <class Context, class Domain, class Selector, class Retention>
    static CbsSearchResult run(Context& context,
                               Domain& domain,
                               const Selector& selector,
                               const Retention& retention,
                               double factor) {
        if constexpr (CbsCompleteConflictSelector<Selector, Context>)
            return searchReservationCbs(context,
                                        domain,
                                        selector,
                                        retention,
                                        CbsEesOpenFactory{CbsFocalFactorBound(factor)},
                                        CbsEvaluatedSearchLifecycle{});
        else
            throw query_detail::QueryFailure(PathStatus::invalidRequest);
    }
};
} // namespace rgn::coordination_detail
