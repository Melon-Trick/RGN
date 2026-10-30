#pragma once
#include <rgn/planning/coordination/frontier/order_contract.h>

#include <memory_resource>
#include <queue>
#include <utility>
#include <vector>
namespace rgn::coordination_detail {
template <class Node, class Greater>
    requires std::copy_constructible<Node> && CbsOpenOrder<Greater, Node>
class CbsBinaryHeapOpen final {
public:
    explicit CbsBinaryHeapOpen(std::pmr::memory_resource* memory, Greater greater = {})
        : nodes_(greater, std::pmr::vector<Node>(memory)) {}
    ~CbsBinaryHeapOpen() = default;
    CbsBinaryHeapOpen(const CbsBinaryHeapOpen&) = delete;
    CbsBinaryHeapOpen& operator=(const CbsBinaryHeapOpen&) = delete;
    CbsBinaryHeapOpen(CbsBinaryHeapOpen&&) = delete;
    CbsBinaryHeapOpen& operator=(CbsBinaryHeapOpen&&) = delete;
    void push(Node node) {
        nodes_.push(std::move(node));
    }
    Node pop() {
        auto node = nodes_.top();
        nodes_.pop();
        return node;
    }
    bool empty() const {
        return nodes_.empty();
    }
    void clear() {
        while (!nodes_.empty())
            nodes_.pop();
    }

private:
    std::priority_queue<Node, std::pmr::vector<Node>, Greater> nodes_;
};
} // namespace rgn::coordination_detail
