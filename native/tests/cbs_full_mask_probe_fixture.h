#pragma once
#include <rgn/motion/control/cbs/first_scalar_pair_slot.h>
#include <rgn/motion/control/cbs/pair_estimate_slots.h>
#include <rgn/motion/control/cbs/shared_probe_route_pair_minimum.h>

#include <array>
#include <bit>
#include <limits>
#include <stdexcept>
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
template <class Selector, class Slots = CbsPairEstimateSlots>
inline void verifyPolicy() {
    std::size_t cases{};
    for (bool reverse : {false, true})
        for (bool high : {false, true})
            for (std::size_t cap : {1U, 7U, 16U, 4096U})
                for (unsigned mode = 0; mode < 4; ++mode)
                    for (unsigned ma = 1; ma < 8; ++ma)
                        for (unsigned mb = 1; mb < 8; ++mb) {
                            if (std::has_single_bit(ma) && std::has_single_bit(mb))
                                continue;
                            const std::array<std::size_t, 3> routes{
                                0, high ? 30U : 1U, high ? 63U : 2U};
                            const auto mask = [&](unsigned value) {
                                std::uint64_t out{};
                                for (unsigned i = 0; i < 3; ++i)
                                    if (value & (1U << i))
                                        out |= std::uint64_t{1} << routes[i];
                                return out;
                            };
                            std::size_t work{}, firstCalls{}, ordinaryCalls{};
                            Context context{cap, &work, {&work}};
                            Storage<Slots> storage;
                            CbsRoutePairQuery q{reverse ? 1U : 0U,
                                                reverse ? 0U : 1U,
                                                mask(ma),
                                                mask(mb),
                                                std::has_single_bit(ma) ? 2U : 0U,
                                                std::has_single_bit(mb) ? 3U : 0U};
                            const auto value = [&](Option a, Option b) -> std::optional<double> {
                                if (mode == 3 || (a.route + b.route + mode) % 3 == 0)
                                    return std::nullopt;
                                return context.cost(q.a, a) + context.cost(q.b, b)
                                       + .25 * double((a.route + 2 * b.route + mode) % 5);
                            };
                            std::optional<double> optimum;
                            for (unsigned i = 0; i < 3; ++i)
                                for (unsigned j = 0; j < 3; ++j)
                                    if ((ma & (1U << i)) && (mb & (1U << j))) {
                                        const auto v = value({routes[i], q.firstTick},
                                                             {routes[j], q.secondTick});
                                        if (v && (!optimum || *v < *optimum))
                                            optimum = v;
                                    }
                            const auto calculate = [&](Option a, Option b) {
                                return CbsPairEstimate{value(a, b), true};
                            };
                            const auto ordinary = [&](Option a, Option b, double) {
                                ++ordinaryCalls;
                                const auto key = CbsPairQueryIdentity::scalar(q.a, q.b, a, b);
                                const auto hash = CbsPairQueryIdentity::slot(key);
                                const auto cached = storage.lookup(
                                    key, CbsPairEstimateKind::route, hash, cap, context.expand);
                                if (cached)
                                    return cached->cost;
                                const auto v = calculate(a, b);
                                storage.remember(key, CbsPairEstimateKind::route, hash, v);
                                return v.cost;
                            };
                            const auto first = [&](Option a,
                                                   Option b,
                                                   double,
                                                   std::optional<CbsPairEstimate> cached) {
                                ++firstCalls;
                                if (cached)
                                    return *cached;
                                const auto v = calculate(a, b);
                                const auto key = CbsPairQueryIdentity::scalar(q.a, q.b, a, b);
                                storage.remember(key,
                                                 CbsPairEstimateKind::route,
                                                 CbsPairQueryIdentity::slot(key),
                                                 v);
                                return v;
                            };
                            const CbsSharedProbeRoutePairMinimum<Selector> strategy;
                            static_assert(CbsRoutePairMinimumStrategy<decltype(strategy),
                                                                      Context,
                                                                      Storage<Slots>,
                                                                      decltype(ordinary),
                                                                      decltype(first)>);
                            if (strategy(context,
                                         q,
                                         -std::numeric_limits<double>::infinity(),
                                         storage,
                                         ordinary,
                                         first)
                                    != optimum
                                || firstCalls != 1 || storage.reads != 1 + ordinaryCalls
                                || work < storage.reads)
                                throw std::runtime_error("full-mask priming changed finite optimum "
                                                         "or introduced hidden reads");
                            const auto beforeWork = work, beforeReads = storage.reads,
                                       beforeOrdinary = ordinaryCalls;
                            if (strategy(context,
                                         q,
                                         -std::numeric_limits<double>::infinity(),
                                         storage,
                                         ordinary,
                                         first)
                                    != optimum
                                || work != beforeWork + 1 || storage.reads != beforeReads + 1
                                || firstCalls != 1 || ordinaryCalls != beforeOrdinary)
                                throw std::runtime_error("full-mask exact aggregate did not reuse "
                                                         "exactly one paid read");
                            const auto firstKey = CbsPairQueryIdentity::scalar(
                                q.a,
                                q.b,
                                {static_cast<std::size_t>(std::countr_zero(q.firstRoutes)),
                                 q.firstTick},
                                {static_cast<std::size_t>(std::countr_zero(q.secondRoutes)),
                                 q.secondTick});
                            const CbsPairEstimateKey fullKey{
                                q.a, q.b, q.firstRoutes, q.secondRoutes, q.firstTick, q.secondTick};
                            if (CbsFirstScalarPairSlot{}(firstKey, fullKey)
                                != CbsPairQueryIdentity::slot(firstKey))
                                throw std::runtime_error("retained first-scalar policy changed");
                            ++cases;
                        }
    if (cases != 2560)
        throw std::runtime_error("full-mask finite matrix incomplete");
}
template <class Selector, class Slots = CbsPairEstimateSlots>
inline void verifyPrefixReuse() {
    for (bool reverse : {false, true})
        for (bool high : {false, true}) {
            std::size_t work{};
            Context context{4096, &work, {&work}};
            Storage<Slots> storage;
            const auto firstRoute = high ? 30U : 1U, secondRoute = high ? 63U : 2U;
            const CbsRoutePairQuery a{reverse ? 1U : 0U,
                                      reverse ? 0U : 1U,
                                      1 | (std::uint64_t{1} << firstRoute),
                                      1,
                                      0,
                                      0};
            auto b = a;
            b.firstRoutes = 1 | (std::uint64_t{1} << secondRoute);
            const auto value = [&](Option x) {
                return x.route == 0 ? 100. : x.route == firstRoute ? 80. : 60.;
            };
            const auto ordinary = [&](Option x, Option y, double) -> std::optional<double> {
                const auto key = CbsPairQueryIdentity::scalar(a.a, a.b, x, y);
                const auto hash = CbsPairQueryIdentity::slot(key);
                const auto cached = storage.lookup(
                    key, CbsPairEstimateKind::route, hash, context.maximumNodes, context.expand);
                if (cached)
                    return cached->cost;
                storage.remember(key, CbsPairEstimateKind::route, hash, {value(x), true});
                return value(x);
            };
            const auto first =
                [&](Option x, Option y, double, std::optional<CbsPairEstimate> cached) {
                    if (cached)
                        return *cached;
                    const auto key = CbsPairQueryIdentity::scalar(a.a, a.b, x, y);
                    storage.remember(key,
                                     CbsPairEstimateKind::route,
                                     CbsPairQueryIdentity::slot(key),
                                     {value(x), true});
                    return CbsPairEstimate{value(x), true};
                };
            const CbsSharedProbeRoutePairMinimum<Selector> strategy;
            const auto ceiling = -std::numeric_limits<double>::infinity();
            if (strategy(context, a, ceiling, storage, ordinary, first) != 80.
                || strategy(context, b, ceiling, storage, ordinary, first) != 60.)
                throw std::runtime_error("prefix-sharing masks lost their independent minima");
            const auto previous = work;
            if (strategy(context, a, ceiling, storage, ordinary, first) != 80.
                || work != previous + 1)
                throw std::runtime_error(
                    "another mask with the same first scalar evicted the complete minimum");
        }
}
inline void verify() {
    verifyPolicy<CbsFirstScalarPairSlot>();
    verifyPolicy<CbsFullMaskPairSlot>();
    verifyPrefixReuse<CbsFullMaskPairSlot>();
}
} // namespace cbs_test::full_mask_probe
