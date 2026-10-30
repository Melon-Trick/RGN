#pragma once
#include <rgn/planning/coordination/cbs_frontier.h>
#include <rgn/planning/coordination/frontier/binary_heap.h>
#include <rgn/planning/coordination/frontier/open_contract.h>
#include <rgn/planning/coordination/frontier/order_contract.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iostream>
#include <memory>
#include <memory_resource>
#include <queue>
#include <stdexcept>
#include <type_traits>
#include <vector>

#include "cbs_node_retention_fixture.h"
namespace cbs_test::open_queue {
using namespace rgn::coordination_detail;
using Memory = cbs_test::node_retention::Memory;
inline void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
struct Value {
    std::uint64_t priority;
    std::size_t serial;
};
using Node = std::shared_ptr<Value>;
struct Order {
    bool reverse{};
    bool operator()(const Node& a, const Node& b) const {
        if (a->priority != b->priority)
            return reverse ? a->priority < b->priority : a->priority > b->priority;
        return a->serial > b->serial;
    }
};
using Heap = CbsBinaryHeapOpen<Node, Order>;
using Reference = std::priority_queue<Node, std::pmr::vector<Node>, Order>;
struct WrongOrder {
    int operator()(const Node&, const Node&) const {
        return 0;
    }
};
struct CopyOwner {
    void push(const Node&) {}
    Node pop() {
        return {};
    }
    bool empty() const {
        return true;
    }
    void clear() {}
};
inline Node value(std::uint64_t priority, std::size_t serial) {
    return std::make_shared<Value>(Value{priority, serial});
}
inline void trace(std::size_t count, std::uint64_t seed, bool reverse, std::size_t& operations) {
    Memory referenceMemory, candidateMemory;
    {
        Heap heap(&candidateMemory, Order{reverse});
        Reference reference(Order{reverse}, std::pmr::vector<Node>(&referenceMemory));
        for (std::size_t i = 0; i < count; ++i) {
            seed = seed * 6364136223846793005ULL + 1442695040888963407ULL;
            auto node = value(seed % 17, i);
            heap.push(node);
            reference.push(node);
            ++operations;
        }
        require(referenceMemory.live == candidateMemory.live
                    && referenceMemory.peak == candidateMemory.peak
                    && referenceMemory.calls == candidateMemory.calls,
                "heap storage differs from original PMR queue");
        while (!reference.empty()) {
            auto expected = reference.top();
            reference.pop();
            require(!heap.empty() && heap.pop() == expected,
                    "heap changed ties, priorities or node identity");
            ++operations;
        }
        require(heap.empty(), "heap retains an unadmitted node");
        auto payload = value(1, 1);
        std::weak_ptr<Value> weak = payload;
        heap.push(std::move(payload));
        heap.clear();
        require(heap.empty() && weak.expired(), "clear retained payload ownership");
    }
    require(referenceMemory.live == 0 && candidateMemory.live == 0, "heap PMR storage leaked");
}
struct Factory {
    std::unique_ptr<Order> order;
    Heap make(std::pmr::memory_resource* memory) const {
        return Heap(memory, *order);
    }
};
inline void factoryOwnership() {
    Memory memory;
    std::size_t admitted{};
    {
        Factory factory{std::make_unique<Order>(Order{true})};
        using Frontier = CbsFrontier<Node, std::size_t, Order, std::less<>, Heap>;
        static_assert(CbsOpenFactory<Factory, Heap>);
        Frontier frontier(2, admitted, &memory, factory);
        factory.order.reset();
        require(frontier.admit(1) && !frontier.admit(1) && frontier.admit(2) && admitted == 2,
                "canonical admission changed");
        frontier.push(value(1, 1));
        frontier.push(value(2, 2));
        require(frontier.pop()->priority == 2, "queue borrowed the factory or lost owned order");
        bool refused{};
        try {
            frontier.admit(3);
        } catch (const rgn::query_detail::QueryFailure& error) {
            refused = error.status == rgn::PathStatus::budgetExceeded;
        }
        require(refused && admitted == 2, "queue bypassed canonical node quota");
        frontier.clearOpen();
        require(frontier.empty(), "frontier clear kept payload");
    }
    require(memory.live == 0, "factory PMR storage leaked");
}
inline void refusal() {
    Memory memory;
    {
        Heap heap(&memory);
        memory.refuse = true;
        bool refused{};
        try {
            heap.push(value(1, 1));
        } catch (const std::bad_alloc&) {
            refused = true;
        }
        require(refused && heap.empty() && memory.live == 0,
                "heap lost allocation refusal guarantee");
        memory.refuse = false;
        heap.push(value(1, 1));
        require(heap.pop()->serial == 1 && heap.empty(), "refused heap failed to resume");
    }
    require(memory.live == 0, "refused heap leaked");
}
inline void verify() {
    static_assert(CbsOpenOrder<Order, Node>);
    static_assert(!CbsOpenOrder<WrongOrder, Node>);
    static_assert(CbsOpenQueue<Heap, Node>);
    static_assert(!CbsOpenQueue<CopyOwner, Node>);
    static_assert(!std::is_copy_constructible_v<Heap> && !std::is_move_constructible_v<Heap>);
    std::size_t operations{}, traces{};
    for (std::size_t count : {0U, 1U, 2U, 7U, 64U, 2048U})
        for (std::uint64_t seed : {0ULL, 1ULL, 0x8000000000000000ULL, 0xffffffffffffffffULL})
            for (bool reverse : {false, true}) {
                trace(count, seed, reverse, operations);
                ++traces;
            }
    factoryOwnership();
    refusal();
    require(traces == 48 && operations == 33952, "heap equivalence coverage changed");
    std::cout << "heap_equivalence_traces=" << traces << " operations=" << operations
              << " PMR_same=passed factory_owned=passed canonical_quota=passed "
                 "allocation_refusal=passed leaks=0\n";
}
} // namespace cbs_test::open_queue
