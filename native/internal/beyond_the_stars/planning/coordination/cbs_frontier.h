#pragma once

#include <beyond_the_stars/planning/core/query_failure.h>

#include <cstddef>
#include <memory_resource>
#include <queue>
#include <set>
#include <utility>
#include <vector>

namespace beyond_the_stars::coordination_detail {
/// Shared CBS high-level admission: canonical constraint sets, bounded retained search
/// frontier and stable algorithm-specific ordering. Low-level route semantics stay separate.
template <class Node, class Key, class Greater, class KeyLess>
class CbsFrontier final {
public:
    CbsFrontier(std::size_t maximum,
                std::size_t& admitted,
                std::pmr::memory_resource* memory = std::pmr::get_default_resource())
        : maximum_(maximum), admitted_(admitted), open_(Greater{}, std::pmr::vector<Node>(memory)),
          seen_(KeyLess{}, memory) {}

    bool admit(const Key& key) {
        if (seen_.contains(key))
            return false;
        charge();
        seen_.insert(key);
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
    void push(Node node) {
        open_.push(std::move(node));
    }
    Node pop() {
        auto node = open_.top();
        open_.pop();
        return node;
    }
    bool empty() const {
        return open_.empty();
    }
    void clearOpen() {
        while (!open_.empty())
            open_.pop();
    }

private:
    std::size_t maximum_;
    std::size_t& admitted_;
    std::priority_queue<Node, std::pmr::vector<Node>, Greater> open_;
    std::pmr::set<Key, KeyLess> seen_;
};
} // namespace beyond_the_stars::coordination_detail
