#pragma once
#include <rgn/motion/control/cbs/search/arrival_floor.h>
#include <rgn/motion/control/cbs/search/arrival_preference.h>
#include <rgn/motion/control/cbs/search/bounded_factory.h>
#include <rgn/motion/control/cbs/search/exact_order.h>
#include <rgn/motion/control/cbs/search/factor_bound.h>
#include <rgn/planning/coordination/frontier/binary_heap.h>
#include <rgn/planning/coordination/frontier/focal.h>
#include <rgn/planning/coordination/frontier/open_contract.h>
#include <rgn/planning/core/query_failure.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <limits>
#include <memory>
#include <memory_resource>
#include <stdexcept>
#include <vector>

#include "cbs_node_retention_fixture.h"
namespace cbs_test::bounded_open {
using namespace rgn;
using namespace rgn::coordination_detail;
inline void require(bool value, const char* why) {
    if (!value)
        throw std::runtime_error(why);
}
struct Node {
    double cost, lowerBound;
    std::size_t serial;
};
using Ptr = std::shared_ptr<Node>;
using Open =
    CbsFocalOpen<Ptr, CbsFocalArrivalFloor, CbsFocalFactorBound, CbsFocalArrivalPreference>;
inline Ptr node(double floor, double cost, std::size_t serial) {
    return std::make_shared<Node>(Node{cost, floor, serial});
}
inline std::vector<Ptr> input(std::size_t seed, bool reverse) {
    std::vector<Ptr> active;
    for (std::size_t i = 0; i < 48; ++i) {
        const auto serial = reverse ? 47 - i : i;
        const double floor = static_cast<double>((serial * 17 + seed) % 31) * .125;
        active.push_back(node(
            floor, std::min(floor, static_cast<double>((serial * 7 + seed) % 13) * .125), serial));
    }
    return active;
}
inline void selected(const std::vector<Ptr>& active, const Ptr& chosen, double factor) {
    const auto minimum =
        std::min_element(active.begin(), active.end(), [](const Ptr& a, const Ptr& b) {
            return a->lowerBound < b->lowerBound;
        });
    const double floor = (*minimum)->lowerBound;
    require(chosen->lowerBound >= floor
                && static_cast<long double>(chosen->lowerBound)
                       <= static_cast<long double>(floor) * static_cast<long double>(factor),
            "focal eligibility exceeded factor");
    require(std::find(active.begin(), active.end(), chosen) != active.end(),
            "pop repeated or invented identity");
}
inline void order(std::size_t seed, bool reverse, double factor) {
    node_retention::Memory memory;
    {
        Open open(&memory, CbsFocalFactorBound(factor));
        CbsBinaryHeapOpen<Ptr, CbsNodeGreater<Node>> exact(&memory);
        auto active = input(seed, reverse);
        for (const auto& value : active) {
            open.push(value);
            exact.push(value);
        }
        while (!active.empty()) {
            const auto chosen = open.pop();
            selected(active, chosen, factor);
            if (factor == 1.)
                require(chosen == exact.pop(), "factor one changed exact queue order");
            active.erase(std::find(active.begin(), active.end(), chosen));
        }
        require(open.empty(), "queue lost retained node");
    }
    require(memory.live == 0, "queue leaked PMR storage");
}
inline void ownership() {
    node_retention::Memory memory;
    {
        auto open = [&] {
            CbsBoundedArrivalOpenFactory factory(1.25);
            auto bound = factory.bind<Ptr, CbsNodeGreater<Node>>();
            return bound.make(&memory);
        }();
        open.push(node(1, 1, 0));
        open.push(node(1.125, 1.125, 1));
        require(open.pop()->serial == 1,
                "Open borrowed destroyed factory or lost arrival preference");
        std::weak_ptr<Node> weak;
        {
            auto payload = node(1, 1, 2);
            weak = payload;
            open.push(std::move(payload));
        }
        require(!weak.expired(), "Open did not own payload");
        open.clear();
        require(weak.expired() && open.empty(), "clear retained payload");
        memory.refuse = true;
        bool refused{};
        try {
            Open fresh(&memory, CbsFocalFactorBound(1.25));
            fresh.push(node(1, 1, 0));
        } catch (const std::bad_alloc&) {
            refused = true;
        }
        require(refused, "queue bypassed PMR refusal");
        memory.refuse = false;
    }
    require(memory.live == 0, "ownership/refusal leaked PMR");
}
inline void invalid() {
    node_retention::Memory memory;
    Open open(&memory, CbsFocalFactorBound(1.25));
    for (double floor :
         {-1., std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN()}) {
        bool refused{};
        try {
            open.push(node(floor, 0, 0));
        } catch (const query_detail::QueryFailure& error) {
            refused = error.status == PathStatus::budgetExceeded;
        }
        require(refused && open.empty() && memory.calls == 0,
                "invalid floor entered queue or allocated");
    }
    for (double factor : {-1.,
                          .999,
                          std::numeric_limits<double>::infinity(),
                          std::numeric_limits<double>::quiet_NaN()}) {
        bool refused{};
        try {
            static_cast<void>(CbsBoundedArrivalOpenFactory(factor));
        } catch (const query_detail::QueryFailure& error) {
            refused = error.status == PathStatus::invalidRequest;
        }
        require(refused && memory.calls == 0, "invalid factor reached storage");
    }
}
inline void verify() {
    static_assert(CbsOpenQueue<Open, Ptr>);
    for (std::size_t seed = 0; seed < 32; ++seed)
        for (bool reverse : {false, true})
            for (double factor : {1., std::nextafter(1., 2.), 1.01, 1.25, 1.5, 2.})
                order(seed, reverse, factor);
    ownership();
    invalid();
    std::cout
        << "runtime_focal_traces=384 pops=18432 factor_one_exact=passed ownership_refusal=passed\n";
}
} // namespace cbs_test::bounded_open
