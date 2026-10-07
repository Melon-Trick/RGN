#pragma once
#include <rgn/planning/coordination/frontier/focal_contract.h>
#include <rgn/planning/core/query_failure.h>

#include <algorithm>
#include <cmath>
#include <memory_resource>
#include <utility>
#include <vector>

namespace rgn::coordination_detail {
// Query-local PMR owner; resource survives destruction, pop requires nonempty.
// Bound is owned by value; no factory configuration is borrowed after binding.
// Clear releases payloads and may retain capacity. Push is amortized O(1), pop
// scans O(frontier size), storage O(maximum admitted nodes). The common search
// owns admission, cancellation, quotas, deduplication and expanded retention.
template <class Node, class Floor, class Bound, class Preferred>
    requires CbsFocalPriority<Floor, Bound, Preferred, Node>
class CbsFocalOpen final {
public:
    explicit CbsFocalOpen(std::pmr::memory_resource* memory, Bound bound)
        : nodes_(memory), bound_(std::move(bound)) {}
    ~CbsFocalOpen() = default;
    CbsFocalOpen(const CbsFocalOpen&) = delete;
    CbsFocalOpen& operator=(const CbsFocalOpen&) = delete;
    CbsFocalOpen(CbsFocalOpen&&) = delete;
    CbsFocalOpen& operator=(CbsFocalOpen&&) = delete;
    void push(Node node) {
        const auto floor = Floor{}(node);
        if (!std::isfinite(floor) || floor < 0)
            throw query_detail::QueryFailure(PathStatus::budgetExceeded);
        nodes_.push_back(std::move(node));
    }
    Node pop() {
        const auto minimum =
            std::min_element(nodes_.begin(), nodes_.end(), [](const Node& a, const Node& b) {
                return Floor{}(a) < Floor{}(b);
            });
        const auto floor = Floor{}(*minimum);
        const auto ceiling = bound_(floor);
        if (!std::isfinite(ceiling) || ceiling < floor)
            throw query_detail::QueryFailure(PathStatus::budgetExceeded);
        auto selected = minimum;
        for (auto node = nodes_.begin(); node != nodes_.end(); ++node)
            if (Floor{}(*node) <= ceiling && Preferred{}(*node, *selected))
                selected = node;
        auto result = std::move(*selected);
        if (selected != nodes_.end() - 1)
            *selected = std::move(nodes_.back());
        nodes_.pop_back();
        return result;
    }
    bool empty() const {
        return nodes_.empty();
    }
    void clear() {
        nodes_.clear();
    }

private:
    std::pmr::vector<Node> nodes_;
    const Bound bound_;
};
} // namespace rgn::coordination_detail
