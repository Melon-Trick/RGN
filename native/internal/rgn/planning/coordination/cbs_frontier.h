#pragma once

#include <rgn/planning/coordination/frontier/binary_heap.h>
#include <rgn/planning/coordination/frontier/open_contract.h>
#include <rgn/planning/core/query_failure.h>

#include <concepts>
#include <cstddef>
#include <memory_resource>
#include <set>
#include <utility>

namespace rgn::coordination_detail {
/// Shared CBS high-level admission: canonical constraint sets, bounded retained search
/// frontier and stable algorithm-specific ordering. Low-level route semantics stay separate.
template <class Node,
          class Key,
          class Greater,
          class KeyLess,
          class Open = CbsBinaryHeapOpen<Node, Greater>>
    requires(CbsOpenQueue<Open, Node> || CbsObservedOpenQueue<Open, Node>)
class CbsFrontier final {
public:
    CbsFrontier(std::size_t maximum,
                std::size_t& admitted,
                std::pmr::memory_resource* memory = std::pmr::get_default_resource())
        : maximum_(maximum), admitted_(admitted), open_(memory), seen_(KeyLess{}, memory) {}

    template <class Factory>
        requires CbsOpenFactory<Factory, Open>
    CbsFrontier(std::size_t maximum,
                std::size_t& admitted,
                std::pmr::memory_resource* memory,
                const Factory& factory)
        : maximum_(maximum), admitted_(admitted), open_(factory.make(memory)),
          seen_(KeyLess{}, memory) {}
    ~CbsFrontier() = default;
    CbsFrontier(const CbsFrontier&) = delete;
    CbsFrontier& operator=(const CbsFrontier&) = delete;
    CbsFrontier(CbsFrontier&&) = delete;
    CbsFrontier& operator=(CbsFrontier&&) = delete;
    bool admit(const Key& key) {
        if (seen_.contains(key))
            return false;
        charge();
        seen_.insert(key);
        return true;
    }
    // Serial same-container ownership transition. Transform must preserve the
    // full comparison key and provide the strong guarantee before returning;
    // it may move fields only after all potentially throwing construction.
    // Extract before transformation: keys are never mutated inside the tree.
    // Allocation failures restore the original node handle without re-admission.
    template <class Transform>
        requires requires(const Transform& transform) {
            { transform() } -> std::same_as<Key>;
        }
    bool rebindKey(const Key& key, const Transform& transform) {
        auto retained = seen_.extract(key);
        if (retained.empty())
            return false;
        try {
            retained.value() = transform();
        } catch (...) {
            seen_.insert(std::move(retained));
            throw;
        }
        seen_.insert(std::move(retained));
        return true;
    }
    void charge() {
        if (admitted_ >= maximum_)
            throw query_detail::QueryFailure(PathStatus::budgetExceeded);
        ++admitted_;
    }
    void forget(const Key& key) {
        seen_.erase(key);
    }
    void push(Node node)
        requires CbsOpenQueue<Open, Node>
    {
        open_.push(std::move(node));
    }
    template <class Observation>
    void push(Node node, Observation observation)
        requires CbsObservedOpenQueue<Open, Node>
    {
        open_.push(std::move(node), observation);
    }
    auto selectedObservation() const
        requires CbsObservedOpenQueue<Open, Node>
    {
        return open_.selectedObservation();
    }
    void finishExpansion()
        requires CbsObservedOpenQueue<Open, Node>
    {
        open_.finishExpansion();
    }
    Node pop() {
        return open_.pop();
    }
    bool empty() const {
        return open_.empty();
    }
    void clearOpen() {
        open_.clear();
    }

private:
    std::size_t maximum_;
    std::size_t& admitted_;
    Open open_;
    std::pmr::set<Key, KeyLess> seen_;
};
} // namespace rgn::coordination_detail
