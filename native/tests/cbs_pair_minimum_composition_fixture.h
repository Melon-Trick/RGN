#pragma once
#include <rgn/motion/control/cbs/pair_cache_storage.h>
#include <rgn/motion/control/cbs/shared_probe_route_pair_minimum.h>
#include <rgn/motion/control/coupling_bounds/first_positive_disjoint_groups.h>
#include <rgn/motion/control/coupling_bounds/native_objective_sum.h>
#include <rgn/motion/control/pair_matching/positive_pair_group.h>
#include <rgn/motion/control/reservation_cbs_relative_domain.h>
#include <rgn/motion/control/reservation_cbs_search.h>
#include <rgn/motion/control/reservation_pair_estimate_contract.h>
#include <rgn/motion/control/reservation_route_pair_paid_estimate_contract.h>
#include <rgn/planning/core/query_failure.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <new>
#include <optional>
#include <ranges>
#include <span>
#include <stdexcept>
#include <utility>

#include "cbs_difference_bounds_fixture.h"
namespace cbs_test::minimum_composition {
using namespace rgn::coordination_detail;
inline void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
struct Observation {
    CbsRoutePairQuery query{};
    CbsPairEstimate estimate{};
    double current{};
};
struct Trace {
    std::array<Observation, 128> values{};
    std::size_t count{}, live{}, moves{};
    void record(CbsRoutePairQuery query, CbsPairEstimate estimate, double current) {
        require(count < values.size(), "composition trace capacity exhausted");
        values[count++] = {query, estimate, current};
    }
};
// Test-only policy: owns its participation; borrows the longer-lived query trace.
// No copy/default constructor and no mutable invocation. The real shared producer
// computes once; only copied query/result values survive the synchronous call.
class OwnedMinimum {
    Trace* trace_;

public:
    explicit OwnedMinimum(Trace& trace) noexcept : trace_(&trace) {
        ++trace_->live;
    }
    OwnedMinimum(const OwnedMinimum&) = delete;
    OwnedMinimum& operator=(const OwnedMinimum&) = delete;
    OwnedMinimum(OwnedMinimum&& other) noexcept : trace_(std::exchange(other.trace_, nullptr)) {
        if (trace_)
            ++trace_->moves;
    }
    OwnedMinimum& operator=(OwnedMinimum&&) = delete;
    ~OwnedMinimum() {
        if (trace_)
            --trace_->live;
    }
    template <class Context, class Storage, class Oracle, class First>
    std::optional<double> operator()(Context& context,
                                     const CbsRoutePairQuery& query,
                                     double current,
                                     Storage& storage,
                                     const Oracle& oracle,
                                     const First& first) const {
        const CbsSharedProbeRoutePairMinimum producer;
        static_assert(
            CbsRoutePairPaidEstimateStrategy<decltype(producer), Context, Storage, Oracle, First>);
        const auto value = producer.estimate(context, query, current, storage, oracle, first);
        trace_->record(query, value, current);
        return value.cost;
    }
};
struct Scenario {
    unsigned mode{};
    bool reverse{};
    std::size_t capacity{16}, memory{150000}, limit{std::numeric_limits<std::size_t>::max()};
    rgn::PathStatus refusal{rgn::PathStatus::budgetExceeded};
};
struct Outcome {
    std::array<std::optional<double>, 2> bounds{};
    std::array<CbsOption, 4> options{};
    std::array<std::uint64_t, 4> masks{};
    std::size_t work{}, unary{}, conflicts{}, admitted{}, peak{};
    std::optional<rgn::PathStatus> refusal;
    bool allocationFailure{};
    bool operator==(const Outcome&) const = default;
};
// Force visits through the shared fold to test the domain's strategy port.
// The production physical eligibility remains covered by the historical suite.
struct VisitPairs {
    template <class Context, class Node>
    bool operator()(const Context&, const Node&, std::size_t, std::size_t) const noexcept {
        return true;
    }
};
struct Matching {
    template <class Context, class Node, CbsMatchingPairOracle Oracle>
    CbsPairMatchingResult operator()(Context& context, Node& node, const Oracle& oracle) const {
        CbsNativeGroupObjectiveSum sum(node.cost);
        return CbsFirstPositiveDisjointGroups{}(
            context, node, oracle, CbsPositivePairGroup{}, sum, VisitPairs{});
    }
};
inline auto forecasts() {
    std::array<std::array<rgn::NavigationPreparedReservation, 2>, 4> routes{};
    for (auto& agent : routes)
        for (std::size_t route = 0; route < agent.size(); ++route) {
            auto& forecast = agent[route];
            forecast.canWait = true;
            forecast.schedule.status = rgn::PathStatus::success;
            forecast.schedule.points = {{{0, 0, 0}, 0}, {{float(route + 1), 0, 0}, 2}};
        }
    return routes;
}
template <class Slots, class Minimum>
Outcome run(Scenario scenario, Minimum minimum, Trace* trace = nullptr) {
    difference_bounds::BoundedMemory memory(scenario.memory);
    Outcome result;
    {
        auto routes = forecasts();
        std::array<rgn::NavigationPreparedReservationCatalog, 4> catalogs{};
        for (std::size_t a = 0; a < catalogs.size(); ++a)
            catalogs[a].routes =
                std::span(routes[a]).first(scenario.mode == 0 || scenario.mode == 4 ? 1 : 2);
        const auto expand = [&] {
            if (++result.work > scenario.limit)
                throw rgn::query_detail::QueryFailure(scenario.refusal);
        };
        const auto earliest = [&](std::size_t agent,
                                  std::optional<CbsOption>,
                                  std::span<const CbsFixedOccupancy>,
                                  std::optional<CbsOption> minimumOption,
                                  std::optional<std::size_t> route =
                                      std::nullopt) -> std::optional<CbsOption> {
            ++result.unary;
            expand();
            const auto option = minimumOption.value_or(CbsOption{route.value_or(0), 0});
            const auto blocked = scenario.reverse ? catalogs.size() - 1 : 0;
            if (agent == blocked && (scenario.mode == 3 || (scenario.mode == 2 && !option.route)))
                return std::nullopt;
            return option;
        };
        const auto conflict = [&](std::size_t, CbsOption, std::size_t, CbsOption) {
            ++result.conflicts;
            return false;
        };
        const auto cost = [](std::size_t, CbsOption option) {
            return 2. + double(option.route + option.tick);
        };
        auto context = CbsSearchContext{catalogs.size(),
                                        scenario.capacity,
                                        result.admitted,
                                        &memory,
                                        earliest,
                                        conflict,
                                        cost,
                                        expand,
                                        [](std::span<const CbsOption>) {}};
        using Domain = ReservationCbsRelativeStorageDomain<CbsDefaultDifferenceBoundsLayout,
                                                           Matching,
                                                           CbsDefaultRouteMaskStorage,
                                                           Slots,
                                                           CbsWordPairHistoryFactory,
                                                           CbsDefaultMatchingRefinement,
                                                           CbsDefaultMatchingRefinementEligibility,
                                                           Minimum>;
        try {
            Domain domain(rgn::motion_detail::ReservationCandidateView(catalogs),
                          16,
                          &memory,
                          {},
                          {},
                          {},
                          std::move(minimum));
            if (trace)
                require(trace->live == 1 && trace->moves > 0, "strategy ownership bypassed");
            typename Domain::Node node(&memory);
            node.options.resize(catalogs.size(), CbsOption{0, scenario.mode == 4 ? 2U : 0U});
            context.assignCost(node);
            domain.initialize(context, node);
            for (auto& bound : result.bounds)
                bound = domain.prepare(context, node);
            std::ranges::copy(node.options, result.options.begin());
            std::ranges::copy(node.constraints.routes, result.masks.begin());
        } catch (const rgn::query_detail::QueryFailure& error) {
            result.refusal = error.status;
        } catch (const std::bad_alloc&) {
            result.allocationFailure = true;
        }
    }
    result.peak = memory.peak;
    require(memory.liveBytes() == 0, "strategy prolonged PMR lifetime");
    return result;
}
template <class Slots>
Outcome compare(Scenario scenario) {
    const auto reference = run<Slots>(scenario, CbsSharedProbeRoutePairMinimum{});
    Trace trace;
    const auto candidate = run<Slots>(scenario, OwnedMinimum(trace), &trace);
    require(candidate == reference && trace.live == 0,
            "substitution changed paid protocol or state");
    if (!candidate.refusal && !candidate.allocationFailure) {
        require(trace.count > 0, "consumer bypassed injected minimum");
        for (std::size_t i = 0; i < trace.count; ++i) {
            const auto& value = trace.values[i];
            require(value.query.a < 4 && value.query.b < 4 && value.query.a != value.query.b
                        && value.query.firstRoutes && value.query.secondRoutes,
                    "copied query identity corrupted");
            require(value.estimate.exact
                        || (value.estimate.cost && *value.estimate.cost <= value.current),
                    "partial observation granted a positive matching gain");
        }
    }
    return candidate;
}
template <class Slots>
std::size_t finite() {
    std::size_t count{};
    for (unsigned mode = 0; mode < 5; ++mode)
        for (bool reverse : {false, true})
            for (std::size_t capacity : {1U, 7U, 16U}) {
                const auto result = compare<Slots>({mode, reverse, capacity});
                require(!result.refusal && !result.allocationFailure && result.admitted == 0,
                        "finite composition refused or admitted search nodes");
                require(result.bounds[0] == result.bounds[1], "warm preparation changed objective");
                const std::optional<double> expected =
                    mode == 3 ? std::nullopt
                              : std::optional<double>{mode == 4   ? 16.
                                                      : mode == 2 ? 9.
                                                                  : 8.};
                require(result.bounds[0] == expected, "finite independent objective differs");
                ++count;
            }
    return count;
}
template <class Slots>
std::size_t prefixes() {
    std::size_t count{};
    for (auto refusal : {rgn::PathStatus::cancelled, rgn::PathStatus::budgetExceeded})
        for (std::size_t limit = 0; limit <= 12; ++limit) {
            const auto result = compare<Slots>({2, false, 7, 150000, limit, refusal});
            require(result.refusal == refusal && result.work == limit + 1,
                    "work prefix lost refusal precedence");
            ++count;
        }
    for (std::size_t bytes : {0U, 32U, 128U}) {
        const auto result = compare<Slots>({1, false, 7, bytes});
        require(result.allocationFailure, "PMR threshold was not exercised");
        ++count;
    }
    return count;
}
inline void verify() {
    const auto cases = finite<CbsPairEstimateSlots>() + finite<CbsPackedActorPairEstimateSlots>();
    const auto refusals =
        prefixes<CbsPairEstimateSlots>() + prefixes<CbsPackedActorPairEstimateSlots>();
    std::cout << "minimum_compositions=" << cases << " warm_snapshots=" << cases * 2
              << " work_memory_refusals=" << refusals
              << " move_only_const_ownership=passed layouts=2\n";
}
} // namespace cbs_test::minimum_composition
