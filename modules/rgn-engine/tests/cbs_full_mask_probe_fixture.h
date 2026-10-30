#pragma once
#include <rgn/motion/control/cbs/pairs/full_mask_pair_slot.h>
#include <rgn/motion/control/cbs/pairs/pair_estimate_slots.h>
#include <rgn/motion/control/cbs/pairs/pair_query_identity.h>
#include <rgn/motion/control/cbs/pairs/shared_probe_route_pair_minimum.h>
#include <rgn/motion/control/cbs/pairs/estimate_contract.h>

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <stdexcept>

#include "cbs_first_scalar_pair_slot_reference.h"
namespace cbs_test::full_mask_probe {
using namespace rgn::coordination_detail;
using Option = rgn::motion_detail::ReservationDepartureOption;
struct Context {
    std::size_t maximumNodes;
    std::size_t* work;
    struct Admission {
        std::size_t* count;
        void operator()() const {
            ++*count;
        }
    } expand;
    double cost(std::size_t agent, Option o) const {
        return double(agent) + .25 * double(o.route + o.tick);
    }
};
template <class Slots = CbsPairEstimateSlots>
struct Storage {
    Slots slots{std::pmr::new_delete_resource()};
    std::size_t reads{};
    template <class Expand>
    auto lookup(CbsPairEstimateKey key,
                CbsPairEstimateKind kind,
                std::size_t hash,
                std::size_t max,
                const Expand& e) {
        ++reads;
        return slots.lookup(key, kind, hash, max, e);
    }
    template <class Expand>
    auto probe(CbsPairEstimateKey key,
               CbsPairEstimateKey first,
               std::size_t hash,
               std::size_t max,
               const Expand& e) {
        ++reads;
        return slots.probe(key, first, hash, max, e);
    }
    void remember(CbsPairEstimateKey key,
                  CbsPairEstimateKind kind,
                  std::size_t hash,
                  CbsPairEstimate value) {
        slots.remember(key, kind, hash, value);
    }
    void rememberMinimum(CbsPairEstimateKey key,
                         std::size_t hash,
                         CbsPairEstimate value,
                         CbsPairEstimate first) {
        slots.rememberMinimum(key, hash, value, first);
    }
};

struct Configuration {
    bool reverse, high;
    std::size_t capacity;
    unsigned mode;
};
using Routes = std::array<std::size_t, 3>;
inline Routes routesFor(bool high) {
    return {0, high ? 30U : 1U, high ? 63U : 2U};
}
inline std::uint64_t routeMask(unsigned value, const Routes& routes) {
    std::uint64_t out{};
    for (unsigned i = 0; i < 3; ++i)
        if (value & (1U << i))
            out |= std::uint64_t{1} << routes[i];
    return out;
}
inline CbsRoutePairQuery
queryFor(const Configuration& c, unsigned ma, unsigned mb, const Routes& routes) {
    return {c.reverse ? 1U : 0U,
            c.reverse ? 0U : 1U,
            routeMask(ma, routes),
            routeMask(mb, routes),
            std::has_single_bit(ma) ? 2U : 0U,
            std::has_single_bit(mb) ? 3U : 0U};
}
struct PairCosts {
    const Context& context;
    const CbsRoutePairQuery& query;
    unsigned mode;
    std::optional<double> operator()(Option a, Option b, double) const {
        if (mode == 3 || (a.route + b.route + mode) % 3 == 0)
            return std::nullopt;
        return context.cost(query.a, a) + context.cost(query.b, b)
               + .25 * double((a.route + 2 * b.route + mode) % 5);
    }
};
static_assert(CbsPairEstimateOracle<PairCosts>);
template <CbsPairEstimateOracle Costs>
inline std::optional<double>
exhaustiveMinimum(const CbsRoutePairQuery& query, const Routes& routes, const Costs& costs) {
    std::optional<double> optimum;
    for (auto a : routes)
        for (auto b : routes)
            if ((query.firstRoutes & (std::uint64_t{1} << a))
                && (query.secondRoutes & (std::uint64_t{1} << b))) {
                const auto value = costs({a, query.firstTick}, {b, query.secondTick}, 0.);
                if (value && (!optimum || *value < *optimum))
                    optimum = value;
            }
    return optimum;
}
template <class Slots>
inline void publishScalar(Storage<Slots>& storage,
                          const CbsRoutePairQuery& query,
                          Option a,
                          Option b,
                          CbsPairEstimate value) {
    const auto key = CbsPairQueryIdentity::scalar(query.a, query.b, a, b);
    storage.remember(key, CbsPairEstimateKind::route, CbsPairQueryIdentity::slot(key), value);
}
template <class Slots, CbsPairEstimateOracle Costs>
struct OrdinaryOracle {
    const Context& context;
    Storage<Slots>& storage;
    const CbsRoutePairQuery& query;
    const Costs& costs;
    std::size_t& calls;
    std::optional<double> operator()(Option a, Option b, double ceiling) const {
        ++calls;
        const auto key = CbsPairQueryIdentity::scalar(query.a, query.b, a, b);
        const auto cached = storage.lookup(key,
                                           CbsPairEstimateKind::route,
                                           CbsPairQueryIdentity::slot(key),
                                           context.maximumNodes,
                                           context.expand);
        if (cached)
            return cached->cost;
        const CbsPairEstimate value{costs(a, b, ceiling), true};
        publishScalar(storage, query, a, b, value);
        return value.cost;
    }
};
template <class Slots, CbsPairEstimateOracle Costs>
struct PrimedOracle {
    Storage<Slots>& storage;
    const CbsRoutePairQuery& query;
    const Costs& costs;
    std::size_t& calls;
    CbsPairEstimate
    operator()(Option a, Option b, double ceiling, std::optional<CbsPairEstimate> cached) const {
        ++calls;
        if (cached)
            return *cached;
        const CbsPairEstimate value{costs(a, b, ceiling), true};
        publishScalar(storage, query, a, b, value);
        return value;
    }
};
struct Counters {
    std::size_t work, reads, first, ordinary;
};
inline void
checkInitial(std::optional<double> value, std::optional<double> optimum, Counters counts) {
    if (value != optimum || counts.first != 1 || counts.reads != 1 + counts.ordinary
        || counts.work < counts.reads)
        throw std::runtime_error(
            "full-mask priming changed finite optimum or introduced hidden reads");
}
inline void checkReuse(std::optional<double> value,
                       std::optional<double> optimum,
                       Counters before,
                       Counters after) {
    if (value != optimum || after.work != before.work + 1 || after.reads != before.reads + 1
        || after.first != 1 || after.ordinary != before.ordinary)
        throw std::runtime_error("full-mask exact aggregate did not reuse exactly one paid read");
}
inline void firstScalarIdentity(const CbsRoutePairQuery& q) {
    const auto firstKey = CbsPairQueryIdentity::scalar(
        q.a,
        q.b,
        {static_cast<std::size_t>(std::countr_zero(q.firstRoutes)), q.firstTick},
        {static_cast<std::size_t>(std::countr_zero(q.secondRoutes)), q.secondTick});
    const CbsPairEstimateKey fullKey{
        q.a, q.b, q.firstRoutes, q.secondRoutes, q.firstTick, q.secondTick};
    if (pair_slot_reference::FirstScalarPairSlot{}(firstKey, fullKey)
        != CbsPairQueryIdentity::slot(firstKey))
        throw std::runtime_error("retained first-scalar policy changed");
}
template <class Selector, class Slots>
inline void verifyCase(Configuration c, unsigned ma, unsigned mb) {
    const auto routes = routesFor(c.high);
    std::size_t work{}, firstCalls{}, ordinaryCalls{};
    Context context{c.capacity, &work, {&work}};
    Storage<Slots> storage;
    const auto query = queryFor(c, ma, mb, routes);
    const PairCosts costs{context, query, c.mode};
    const auto optimum = exhaustiveMinimum(query, routes, costs);
    const OrdinaryOracle<Slots, PairCosts> ordinary{context, storage, query, costs, ordinaryCalls};
    const PrimedOracle<Slots, PairCosts> first{storage, query, costs, firstCalls};
    const CbsSharedProbeRoutePairMinimum<Selector> strategy;
    static_assert(CbsPairEstimateOracle<decltype(ordinary)>);
    static_assert(CbsPrimedPairEstimateOracle<decltype(first)>);
    static_assert(CbsRoutePairMinimumStrategy<decltype(strategy),
                                              Context,
                                              Storage<Slots>,
                                              decltype(ordinary),
                                              decltype(first)>);
    const auto ceiling = -std::numeric_limits<double>::infinity();
    const auto initial = strategy(context, query, ceiling, storage, ordinary, first);
    checkInitial(initial, optimum, {work, storage.reads, firstCalls, ordinaryCalls});
    const Counters before{work, storage.reads, firstCalls, ordinaryCalls};
    const auto reused = strategy(context, query, ceiling, storage, ordinary, first);
    checkReuse(reused, optimum, before, {work, storage.reads, firstCalls, ordinaryCalls});
    firstScalarIdentity(query);
}
template <class Selector, class Slots>
inline std::size_t verifyMasks(Configuration configuration) {
    std::size_t cases{};
    for (unsigned ma = 1; ma < 8; ++ma)
        for (unsigned mb = 1; mb < 8; ++mb) {
            if (std::has_single_bit(ma) && std::has_single_bit(mb))
                continue;
            verifyCase<Selector, Slots>(configuration, ma, mb);
            ++cases;
        }
    return cases;
}
template <class Selector, class Slots = CbsPairEstimateSlots>
inline void verifyPolicy() {
    std::size_t cases{};
    for (bool reverse : {false, true})
        for (bool high : {false, true})
            for (std::size_t capacity : {1U, 7U, 16U, 4096U})
                for (unsigned mode = 0; mode < 4; ++mode)
                    cases += verifyMasks<Selector, Slots>({reverse, high, capacity, mode});
    if (cases != 2560)
        throw std::runtime_error("full-mask finite matrix incomplete");
}
struct PrefixCosts {
    std::size_t firstRoute;
    std::optional<double> operator()(Option x, Option, double) const {
        return x.route == 0 ? 100. : x.route == firstRoute ? 80. : 60.;
    }
};
static_assert(CbsPairEstimateOracle<PrefixCosts>);
template <class Selector, class Slots>
inline void verifyPrefixCase(bool reverse, bool high) {
    std::size_t work{}, firstCalls{}, ordinaryCalls{};
    Context context{4096, &work, {&work}};
    Storage<Slots> storage;
    const auto firstRoute = high ? 30U : 1U, secondRoute = high ? 63U : 2U;
    const CbsRoutePairQuery a{
        reverse ? 1U : 0U, reverse ? 0U : 1U, 1 | (std::uint64_t{1} << firstRoute), 1, 0, 0};
    auto b = a;
    b.firstRoutes = 1 | (std::uint64_t{1} << secondRoute);
    const PrefixCosts costs{firstRoute};
    const OrdinaryOracle<Slots, PrefixCosts> ordinary{context, storage, a, costs, ordinaryCalls};
    const PrimedOracle<Slots, PrefixCosts> first{storage, a, costs, firstCalls};
    const CbsSharedProbeRoutePairMinimum<Selector> strategy;
    const auto ceiling = -std::numeric_limits<double>::infinity();
    if (strategy(context, a, ceiling, storage, ordinary, first) != 80.
        || strategy(context, b, ceiling, storage, ordinary, first) != 60.)
        throw std::runtime_error("prefix-sharing masks lost their independent minima");
    const auto previous = work;
    if (strategy(context, a, ceiling, storage, ordinary, first) != 80. || work != previous + 1)
        throw std::runtime_error(
            "another mask with the same first scalar evicted the complete minimum");
}
template <class Selector, class Slots = CbsPairEstimateSlots>
inline void verifyPrefixReuse() {
    for (bool reverse : {false, true})
        for (bool high : {false, true})
            verifyPrefixCase<Selector, Slots>(reverse, high);
}
inline void verify() {
    verifyPolicy<pair_slot_reference::FirstScalarPairSlot>();
    verifyPolicy<CbsFullMaskPairSlot>();
    verifyPrefixReuse<CbsFullMaskPairSlot>();
}
} // namespace cbs_test::full_mask_probe
