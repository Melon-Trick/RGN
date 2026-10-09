#include <rgn/motion/control/cbs/conflict_selection/largest_arrival.h>
#include <rgn/motion/control/cbs/conflict_selection/ranked.h>
#include <rgn/motion/control/cbs/first_conflict.h>
#include <rgn/motion/control/cbs/search/contract.h>
#include <rgn/motion/control/cbs/search/ees_search.h>
#include <rgn/motion/control/cbs/search/factor_bound.h>
#include <rgn/planning/coordination/frontier/open_contract.h>
#include <rgn/planning/core/query_failure.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>
#include <new>
#include <optional>
#include <stdexcept>
#include <utility>

#include "cbs_scratch_resource.h"

namespace {
using namespace rgn::coordination_detail;
void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
struct Node {
    double cost, lowerBound;
    std::size_t serial;
};
using Ptr = std::shared_ptr<Node>;
CbsNodeObservation observation(double cost, double floor, std::size_t conflicts) {
    return {
        {conflicts ? std::optional<CbsConflict>{{0, 1}} : std::nullopt, conflicts}, cost, floor};
}
struct FixedEstimates {
    double estimate(const CbsNodeObservation& node) const noexcept {
        const std::array<double, 3> estimates{16, 13, 100};
        return std::max(node.lowerBound, estimates[node.assessment.count]);
    }
    void observe(const CbsNodeObservation&, const CbsNodeObservation&) noexcept {}
};
void selection(double focalCost, double openCost, std::size_t expected) {
    cbs_test::CbsScratchResource memory;
    {
        CbsEesOpen<Ptr, FixedEstimates> open(&memory, CbsFocalFactorBound(1.25));
        static_assert(CbsObservedOpenQueue<decltype(open), Ptr>);
        static_assert(!CbsOpenQueue<decltype(open), Ptr>);
        for (auto value :
             {Node{10, 10, 0}, Node{openCost, openCost, 1}, Node{focalCost, focalCost, 2}})
            open.push(std::make_shared<Node>(value),
                      observation(value.cost, value.lowerBound, 2 - value.serial));
        require(open.pop()->serial == expected, "EES selected the wrong priority family");
        require(open.selectedObservation().cost <= 12.5, "uncertified expansion selected");
        open.finishExpansion();
        open.clear();
        require(open.empty(), "clear retained nodes");
    }
    require(memory.liveBytes == 0, "priority owner leaked PMR storage");
}
void learning() {
    CbsEesErrors model;
    auto probe = observation(8, 8, 6);
    require(model.estimate(probe) == 8, "unobserved estimate is not the admissible floor");
    model.observe(observation(10, 10, 4), observation(12, 12, 2));
    require(model.estimate(probe) == 14, "one-step errors were not learned");
    model.observe(observation(10, 10, 2), observation(12, 12, 2));
    require(model.estimate(probe) == 20, "error means do not combine expansions");
    probe.lowerBound = 24;
    require(model.estimate(probe) == 24, "learned estimate violated its floor");
    require(model.estimate(observation(8, 8, 0)) == 8, "goal estimate changed actual cost");
    CbsEesErrors uninformative;
    uninformative.observe(observation(1, 1, 2), observation(2, 2, 2));
    require(uninformative.estimate(observation(8, 8, 6)) == 8,
            "uninformative distance produced a division by zero");
    CbsEesErrors extreme;
    const auto maximum = std::numeric_limits<double>::max();
    extreme.observe(observation(0, 0, 1), observation(maximum, maximum, 0));
    require(extreme.estimate(observation(maximum, maximum, std::numeric_limits<std::size_t>::max()))
                == maximum,
            "guidance overflow did not saturate");
}
void ownership() {
    cbs_test::CbsScratchResource memory;
    {
        auto open = [&] {
            auto construction = CbsEesOpenFactory{CbsFocalFactorBound(1.25)}.bind<Ptr, void>();
            return construction.make(&memory);
        }();
        std::weak_ptr<Node> retained;
        {
            auto value = std::make_shared<Node>(Node{1, 1, 0});
            retained = value;
            open.push(std::move(value), observation(1, 1, 0));
        }
        require(!retained.expired(), "queue borrowed its payload");
        open.clear();
        require(retained.expired(), "clear retained a payload");
    }
    require(memory.liveBytes == 0, "factory lifetime leaked scratch");
    memory.failAt = memory.allocations + 1;
    bool refused{};
    {
        CbsEesOpen<Ptr> open(&memory, CbsFocalFactorBound(1.25));
        try {
            open.push(std::make_shared<Node>(Node{1, 1, 0}), observation(1, 1, 0));
        } catch (const std::bad_alloc&) {
            refused = true;
        }
        require(refused && open.empty(), "allocation refusal exposed partial insertion");
    }
    require(memory.liveBytes == 0, "allocation refusal leaked scratch");
}
struct Feedback {
    std::size_t samples{};
    CbsNodeObservation parent{}, child{};
};
struct ObservedModel {
    Feedback& result;
    static double estimate(const CbsNodeObservation& node) noexcept {
        return node.lowerBound;
    }
    void observe(const CbsNodeObservation& parent, const CbsNodeObservation& child) noexcept {
        result = {result.samples + 1, parent, child};
    }
};
void feedback() {
    Feedback result;
    cbs_test::CbsScratchResource memory;
    {
        CbsEesOpen<Ptr, ObservedModel> open(&memory, CbsFocalFactorBound(1.25), {result});
        open.push(std::make_shared<Node>(Node{10, 10, 0}), observation(10, 10, 2));
        require(open.pop()->serial == 0, "feedback root");
        bool rejected{};
        try {
            open.push(std::make_shared<Node>(Node{11, 11, 1}), observation(10, 11, 1));
        } catch (const rgn::query_detail::QueryFailure& failure) {
            rejected = failure.status == rgn::PathStatus::invalidRequest;
        }
        open.finishExpansion();
        require(rejected && open.empty() && result.samples == 0,
                "invalid observation trained or inserted a node");
        open.push(std::make_shared<Node>(Node{10, 10, 2}), observation(10, 10, 2));
        require(open.pop()->serial == 2, "feedback second root");
        open.push(std::make_shared<Node>(Node{12, 12, 3}), observation(12, 12, 1));
        open.push(std::make_shared<Node>(Node{11, 11, 4}), observation(11, 11, 1));
        require(result.samples == 0, "partial expansion trained the model");
        open.finishExpansion();
        require(result.samples == 1 && result.parent.cost == 10 && result.child.cost == 11,
                "completed expansion lost its best admitted child");
        open.finishExpansion();
        require(result.samples == 1, "feedback was counted twice");
        open.clear();
    }
    require(memory.liveBytes == 0, "feedback retained scratch");
}
struct AssessmentContext {
    std::size_t count{4}, calls{};
    auto conflict(std::size_t first, CbsOption, std::size_t second, CbsOption) {
        ++calls;
        return second == first + 1 && first % 2 == 0;
    }
    static double cost(std::size_t agent, CbsOption) {
        return static_cast<double>(agent);
    }
};
void assessment() {
    AssessmentContext context;
    const std::array<CbsOption, 4> options{};
    const auto first = FirstReservationConflict{}.select(context, options);
    require(context.calls == 1 && first == std::optional<CbsConflict>{{0, 1}},
            "historical first-conflict selection changed");
    context.calls = 0;
    const auto complete = FirstReservationConflict{}.assess(context, options);
    require(context.calls == 6 && complete.count == 2 && complete.conflict == first,
            "full assessment duplicated or skipped physical calls");
    context.calls = 0;
    const auto ranked =
        CbsRankedConflictSelector<CbsLargestArrivalPairRank>{}.assess(context, options);
    require(context.calls == 6 && ranked.count == 2
                && ranked.conflict == std::optional<CbsConflict>{{2, 3}},
            "complete assessment lost configured ranking");
}
} // namespace
int main() {
    try {
        selection(12, 12, 2);
        selection(16, 12, 1);
        selection(16, 13, 0);
        learning();
        ownership();
        feedback();
        assessment();
        std::cout << "ees_priorities=3 learning=passed ownership=passed paid_assessment=passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
