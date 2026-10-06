#pragma once
#include <rgn/motion/control/cbs/first_scalar_pair_slot.h>
#include <rgn/motion/control/cbs/full_mask_pair_slot.h>
#include <rgn/motion/control/cbs/pair_estimate_slots.h>
#include <rgn/motion/control/cbs/shared_probe_route_pair_minimum.h>
#include <rgn/motion/control/reservation_pair_estimate_contract.h>
#include <rgn/motion/control/reservation_route_pair_paid_estimate_contract.h>
#include <rgn/planning/core/query_failure.h>

#include <bit>
#include <cstddef>
#include <iostream>
#include <limits>
#include <memory_resource>
#include <optional>
#include <stdexcept>

#include "cbs_full_mask_probe_fixture.h"
#include "cbs_pair_minimum_fixture.h"
namespace cbs_test::paid_estimate {
using namespace rgn::coordination_detail;
using namespace cbs_test::full_mask_probe;
inline void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
inline void check(CbsPairEstimate value, std::optional<double> optimum, double current) {
    require(value.cost.has_value() == optimum.has_value(), "typed estimate lost noPath");
    if (value.exact)
        require(value.cost == optimum, "complete estimate differs from exhaustive oracle");
    else
        require(value.cost && optimum && *value.cost <= current && *optimum <= *value.cost,
                "partial mask minimum was mislabeled or escaped its cutoff");
}
template <class Selector, class Slots>
void finiteCase(Configuration c, unsigned ma, unsigned mb) {
    const auto routes = routesFor(c.high);
    std::size_t work = 0, ordinaryCalls = 0, firstCalls = 0;
    Context context{c.capacity, &work, {&work}};
    Storage<Slots> storage;
    const auto query = queryFor(c, ma, mb, routes);
    const PairCosts costs{context, query, c.mode};
    const auto optimum = exhaustiveMinimum(query, routes, costs);
    const OrdinaryOracle<Slots, PairCosts> ordinary{context, storage, query, costs, ordinaryCalls};
    const PrimedOracle<Slots, PairCosts> first{storage, query, costs, firstCalls};
    const CbsSharedProbeRoutePairMinimum<Selector> strategy;
    static_assert(CbsRoutePairPaidEstimateStrategy<decltype(strategy),
                                                   Context,
                                                   Storage<Slots>,
                                                   decltype(ordinary),
                                                   decltype(first)>);
    const auto cutoff = strategy.estimate(context, query, 100., storage, ordinary, first);
    check(cutoff, optimum, 100.);
    const auto before = work, reads = storage.reads, called = ordinaryCalls + firstCalls;
    const auto hot = strategy.estimate(context, query, 100., storage, ordinary, first);
    check(hot, optimum, 100.);
    require(cutoff.cost == hot.cost && cutoff.exact == hot.exact, "hot cutoff changed provenance");
    require(work == before + 1 && storage.reads == reads + 1
                && ordinaryCalls + firstCalls == called,
            "typed hot cutoff added a read or oracle call");
    const auto complete = strategy.estimate(
        context, query, -std::numeric_limits<double>::infinity(), storage, ordinary, first);
    check(complete, optimum, -std::numeric_limits<double>::infinity());
    require(complete.exact, "uncapped aggregate not complete");
    const auto paid = work, completeReads = storage.reads;
    const auto retained = strategy.estimate(context, query, 0., storage, ordinary, first);
    require(retained.cost == complete.cost && retained.exact && work == paid + 1
                && storage.reads == completeReads + 1,
            "complete hot estimate lost its explicit provenance or charged twice");
}
template <class Selector, class Slots>
std::size_t masks(Configuration c) {
    std::size_t count = 0;
    for (unsigned ma = 1; ma < 8; ++ma)
        for (unsigned mb = 1; mb < 8; ++mb) {
            if (std::has_single_bit(ma) && std::has_single_bit(mb))
                continue;
            finiteCase<Selector, Slots>(c, ma, mb);
            ++count;
        }
    return count;
}
template <class Selector, class Slots>
std::size_t finite() {
    std::size_t count = 0;
    for (bool reverse : {false, true})
        for (bool high : {false, true})
            for (std::size_t capacity : {1U, 7U, 16U, 4096U})
                for (unsigned mode = 0; mode < 4; ++mode)
                    count += masks<Selector, Slots>({reverse, high, capacity, mode});
    require(count == 2560, "typed estimate finite scope incomplete");
    return count;
}
struct Budget {
    std::size_t* work;
    std::size_t maximum;
    bool cancellation;
    void operator()() const {
        if (++*work > maximum)
            throw rgn::query_detail::QueryFailure(cancellation ? rgn::PathStatus::cancelled
                                                               : rgn::PathStatus::budgetExceeded);
    }
};
struct BudgetContext {
    std::size_t maximumNodes;
    Budget expand;
    double cost(std::size_t, Option) const {
        return 0.;
    }
};
template <class Slots>
void prefix(std::size_t limit, bool cancellation) {
    pair_minimum::Memory memory;
    std::size_t work = 0, ordinaryCalls = 0, firstCalls = 0;
    {
        Slots slots(&memory);
        BudgetContext context{1, {&work, limit, cancellation}};
        const CbsRoutePairQuery query{0, 1, 3, 3, 0, 0};
        const auto oracle = [&](Option, Option, double) -> std::optional<double> {
            ++ordinaryCalls;
            context.expand();
            return 3.;
        };
        const auto first = [&](Option, Option, double, std::optional<CbsPairEstimate>) {
            ++firstCalls;
            return CbsPairEstimate{3., true};
        };
        bool refused = false;
        try {
            const auto result = CbsSharedProbeRoutePairMinimum{}.estimate(
                context, query, -1., slots, oracle, first);
            require(limit == 4 && result.exact && result.cost == 3.,
                    "budget prefix escaped its cutoff");
        } catch (const rgn::query_detail::QueryFailure& e) {
            refused = true;
            require(e.status
                        == (cancellation ? rgn::PathStatus::cancelled
                                         : rgn::PathStatus::budgetExceeded),
                    "prefix refusal kind changed");
        }
        require(refused == (limit < 4) && work == (limit < 4 ? limit + 1 : 4),
                "typed estimate changed work prefix");
        require(firstCalls == (limit ? 1U : 0U) && ordinaryCalls == (limit ? work - 1 : 0),
                "primed callback precedence changed");
        require(memory.allocations == (limit ? 1U : 0U), "prefix allocated before admission");
    }
    require(memory.live == 0, "prefix scratch leaked");
}
template <class Slots>
void memory(std::size_t cap, bool cancelled, bool fail) {
    pair_minimum::Memory memory;
    memory.fail = fail;
    std::size_t work = 0;
    Slots slots(&memory);
    pair_minimum::Context context{cap, {&work, cancelled}};
    const CbsRoutePairQuery query{0, 1, 3, 1, 0, 0};
    const auto oracle = [](Option, Option, double) -> std::optional<double> {
        throw std::runtime_error("refused storage reached ordinary oracle");
    };
    const auto first =
        [](Option, Option, double, std::optional<CbsPairEstimate>) -> CbsPairEstimate {
        throw std::runtime_error("refused storage reached primed oracle");
    };
    bool refused = false;
    try {
        static_cast<void>(
            CbsSharedProbeRoutePairMinimum{}.estimate(context, query, 0., slots, oracle, first));
    } catch (const rgn::query_detail::QueryFailure& e) {
        refused = true;
        require(e.status
                    == (cancelled ? rgn::PathStatus::cancelled : rgn::PathStatus::budgetExceeded),
                "admission refusal precedence changed");
    } catch (const std::bad_alloc&) {
        refused = fail && cap != 0 && !cancelled;
    }
    require(refused && work == 1 && !memory.live && !memory.allocations,
            "failed admission retained storage or used credit");
}
template <class Slots>
void refusals() {
    for (std::size_t i = 0; i <= 4; ++i) {
        prefix<Slots>(i, false);
        prefix<Slots>(i, true);
    }
    memory<Slots>(0, true, true);
    memory<Slots>(0, false, true);
    memory<Slots>(1, false, true);
}
inline void verify() {
    const auto count = finite<CbsFirstScalarPairSlot, CbsPairEstimateSlots>()
                       + finite<CbsFullMaskPairSlot, CbsPairEstimateSlots>()
                       + finite<CbsFirstScalarPairSlot, CbsPackedActorPairEstimateSlots>()
                       + finite<CbsFullMaskPairSlot, CbsPackedActorPairEstimateSlots>();
    refusals<CbsPairEstimateSlots>();
    refusals<CbsPackedActorPairEstimateSlots>();
    std::cout
        << "typed_paid_estimates=" << count
        << " partial_full_noPath=passed layouts=2 selectors=2 prefixes=20 admission_refusals=6\n";
}
} // namespace cbs_test::paid_estimate
