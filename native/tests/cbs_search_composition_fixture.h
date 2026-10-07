#pragma once
#include <rgn/motion/control/cbs/node_retention.h>
#include <rgn/motion/control/cbs/search/exact_order.h>
#include <rgn/motion/control/reservation_cbs_search.h>
#include <rgn/planning/coordination/frontier/binary_heap.h>
#include <rgn/planning/coordination/frontier/binary_heap_factory.h>
#include <rgn/planning/coordination/frontier/search_factory_contract.h>

#include <cstddef>
#include <iostream>
#include <memory>
#include <memory_resource>
#include <optional>
#include <span>
#include <stdexcept>

#include "cbs_conflict_selection_fixture.h"
#include "cbs_node_retention_fixture.h"
namespace cbs_test::search_composition {
using namespace rgn;
using namespace rgn::coordination_detail;
inline void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
template <class Node, class Greater>
struct OwnedOrder {
    bool reverseTies{};
    bool operator()(const Node& a, const Node& b) const {
        if (reverseTies && a->lowerBound == b->lowerBound && a->cost == b->cost)
            return a->serial < b->serial;
        return Greater{}(a, b);
    }
};
template <class Node, class Greater>
struct BoundHeap {
    using Open = CbsBinaryHeapOpen<Node, OwnedOrder<Node, Greater>>;
    bool reverseTies;
    Open make(std::pmr::memory_resource* memory) const {
        return Open(memory, OwnedOrder<Node, Greater>{reverseTies});
    }
};
struct ReverseTieFactory {
    bool reverseTies{};
    template <class Node, class Greater>
    BoundHeap<Node, Greater> bind() const {
        return {reverseTies};
    }
};
struct BorrowedConstructionState {
    std::unique_ptr<bool> reverseTies;
    template <class Node, class Greater>
    BoundHeap<Node, Greater> bind() const {
        return {*reverseTies};
    }
};
struct WrongFactory {
    template <class Node, class Greater>
    int bind() const {
        return 0;
    }
};
inline void ownership() {
    using Node = CbsSearchNode<std::pmr::vector<unsigned char>>;
    static_assert(CbsSearchOpenFactory<CbsBinaryHeapOpenFactory,
                                       std::shared_ptr<Node>,
                                       CbsNodeGreater<Node>>);
    static_assert(
        CbsSearchOpenFactory<ReverseTieFactory, std::shared_ptr<Node>, CbsNodeGreater<Node>>);
    static_assert(CbsSearchOpenFactory<BorrowedConstructionState,
                                       std::shared_ptr<Node>,
                                       CbsNodeGreater<Node>>);
    static_assert(!CbsSearchOpenFactory<WrongFactory, std::shared_ptr<Node>, CbsNodeGreater<Node>>);
    node_retention::Memory memory;
    std::size_t admitted{}, work{}, earliestCalls{};
    BorrowedConstructionState factory{std::make_unique<bool>(true)};
    {
        CbsSearchContext context{
            std::size_t{1},
            std::size_t{8},
            admitted,
            &memory,
            [&](std::size_t,
                std::optional<CbsOption>,
                std::span<const CbsFixedOccupancy>,
                std::optional<CbsOption>) -> std::optional<CbsOption> {
                factory.reverseTies.reset();
                ++earliestCalls;
                return CbsOption{0, 0};
            },
            [](std::size_t, CbsOption, std::size_t, CbsOption) { return false; },
            [](std::size_t, CbsOption) { return 1.; },
            [&] { ++work; },
            [](std::span<const CbsOption>) {}};
        BoundProbe domain{1.};
        const auto result = searchReservationCbs(
            context, domain, FirstReservationConflict{}, CbsDefaultNodeRetention{}, factory);
        require(!factory.reverseTies && result.status == CbsSearchStatus::success
                    && result.cost == 1. && result.options.size() == 1 && admitted == 1 && work == 1
                    && earliestCalls == 1,
                "search borrowed factory state after construction or changed root admission");
    }
    require(memory.live == 0, "search factory ownership leaked query-local storage");
}
inline void verify() {
    ownership();
    cbs_test::conflictSelection(ReverseTieFactory{true});
    std::cout << "search_factory_owned=passed root_phases=passed shape_refusal=passed leaks=0\n";
}
} // namespace cbs_test::search_composition
