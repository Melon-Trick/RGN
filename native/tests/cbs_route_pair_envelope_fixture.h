#pragma once
#include <rgn/motion/control/cbs/pairs/fixed_route_pair_envelope.h>
#include <rgn/motion/control/cbs/pairs/route_pair_envelope_minimum.h>
#include <rgn/planning/core/query_failure.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <new>
#include <optional>
#include <span>
#include <stdexcept>
namespace cbs_test::route_pair_envelope {
using namespace rgn::coordination_detail;
using Option = rgn::motion_detail::ReservationDepartureOption;
constexpr std::array<std::size_t, 3> routes{0, 2, 63};
inline std::uint64_t routeMask(unsigned bits) {
    std::uint64_t result{};
    for (std::size_t i = 0; i < routes.size(); ++i)
        if (bits & (1U << i))
            result |= std::uint64_t{1} << routes[i];
    return result;
}
inline std::size_t routeIndex(std::size_t route) {
    return route == 0 ? 0U : route == 2 ? 1U : 2U;
}
struct Specification {
    CbsRoutePairQuery query;
    std::size_t maximum, unary, topology;
    int exponent;
    bool allowed(std::size_t actor, Option option) const {
        const auto index = routeIndex(option.route);
        if ((unary == 2 && actor == query.a && index == 1)
            || (unary == 3 && actor == query.b && index == 2))
            return false;
        return unary != 1 || option.tick % 2 == index % 2;
    }
    bool blocked(Option first, Option second) const {
        const auto displacement =
            static_cast<std::int64_t>(first.tick) - static_cast<std::int64_t>(second.tick);
        const auto left = static_cast<std::int64_t>(routeIndex(first.route) % 2),
                   right = static_cast<std::int64_t>(routeIndex(second.route));
        return topology == 2 || (displacement >= -left && displacement <= right)
               || (topology == 1 && displacement % 3 == 0);
    }
    double arrival(std::size_t actor, Option option) const {
        constexpr std::array<double, 3> weights{1.75, .5, 1.25};
        return std::ldexp(weights[routeIndex(option.route)] + (actor == query.b ? .125 : 0.),
                          exponent)
               + std::ldexp(static_cast<double>(option.tick), exponent - 5);
    }
    double objective(const CbsPairDepartureCorner& corner) const {
        double result{};
        for (std::size_t actor = 0; actor < 64; ++actor)
            result += actor == query.a ? arrival(actor, corner.first)
                      : actor == query.b
                          ? arrival(actor, corner.second)
                          : std::ldexp(1.125, exponent - static_cast<int>(actor % 12));
        return result;
    }
};
struct Observation {
    CbsRoutePairEnvelopeEstimate estimate;
    std::array<std::array<std::size_t, 2>, 9> probes{};
    std::size_t calls{}, corners{}, work{};
    bool returned{};
    std::optional<rgn::PathStatus> refusal;
};
template <class Expand>
struct UnaryAdmission {
    const Specification& spec;
    const Expand& expand;
    std::optional<Option> operator()(std::size_t actor,
                                     std::optional<Option> after,
                                     std::span<const CbsFixedOccupancy> fixed,
                                     std::optional<Option> minimum,
                                     std::optional<std::size_t> route = std::nullopt) const {
        if (after || !fixed.empty() || !minimum || route != minimum->route)
            throw std::runtime_error("route envelope unary admission changed");
        for (auto tick = minimum->tick; tick <= spec.maximum; ++tick) {
            expand();
            if (spec.allowed(actor, {*route, tick}))
                return Option{*route, tick};
        }
        return std::nullopt;
    }
};
inline Observation execute(const Specification& spec,
                           std::size_t budget = std::numeric_limits<std::size_t>::max(),
                           rgn::PathStatus stop = rgn::PathStatus::budgetExceeded) {
    Observation result;
    const auto expand = [&] {
        if (result.work == budget)
            throw rgn::query_detail::QueryFailure(stop);
        ++result.work;
    };
    const UnaryAdmission earliest{spec, expand};
    const auto cost = [&](std::size_t actor, Option option) { return spec.arrival(actor, option); };
    const auto conflict = [&](std::size_t a, Option first, std::size_t b, Option second) {
        if (a != spec.query.a || b != spec.query.b)
            throw std::runtime_error("route envelope actor identity changed");
        return spec.blocked(first, second);
    };
    using Expand = decltype(expand);
    using Earliest = decltype(earliest);
    using Cost = decltype(cost);
    using Conflict = decltype(conflict);
    struct Context {
        Expand expand;
        Earliest earliest;
        Cost cost;
        Conflict conflict;
    };
    Context context{expand, earliest, cost, conflict};
    const auto oracle = [&](Option first, Option second, double ceiling) {
        if (!std::isinf(ceiling) || first.tick != spec.query.firstTick
            || second.tick != spec.query.secondTick)
            throw std::runtime_error("route envelope used scalar ceiling or changed minima");
        result.probes.at(result.calls++) = {first.route, second.route};
        return CbsFixedRoutePairEnvelope{}(
            context, spec.query.a, spec.query.b, first, second, spec.maximum, ceiling);
    };
    const auto objective = [&](std::size_t a, std::size_t b, const CbsPairDepartureCorner& corner) {
        if (a != spec.query.a || b != spec.query.b)
            throw std::runtime_error("whole objective actor identity changed");
        ++result.corners;
        return spec.objective(corner);
    };
    static_assert(CbsRoutePairEnvelopeStrategy<CbsRoutePairEnvelopeMinimum,
                                               decltype(oracle),
                                               decltype(objective)>);
    try {
        result.estimate = CbsRoutePairEnvelopeMinimum{}(spec.query, oracle, objective);
        result.returned = true;
    } catch (const rgn::query_detail::QueryFailure& failure) {
        result.refusal = failure.status;
    }
    return result;
}
struct Metrics {
    std::size_t cases{}, feasible{}, probes{}, corners{}, prefixes{}, empty{};
};
inline std::optional<double> feasibleDepartures(const Specification& spec,
                                                std::size_t first,
                                                std::size_t second,
                                                Metrics& metrics) {
    std::optional<double> result;
    for (auto a = spec.query.firstTick; a <= spec.maximum; ++a)
        for (auto b = spec.query.secondTick; b <= spec.maximum; ++b) {
            const CbsPairDepartureCorner corner{{first, a}, {second, b}};
            if (!spec.allowed(spec.query.a, corner.first)
                || !spec.allowed(spec.query.b, corner.second)
                || spec.blocked(corner.first, corner.second))
                continue;
            ++metrics.feasible;
            const auto value = spec.objective(corner);
            result = result ? std::min(*result, value) : value;
        }
    return result;
}
inline std::optional<double> feasibleMinimum(const Specification& spec, Metrics& metrics) {
    std::optional<double> result;
    for (auto first : routes)
        for (auto second : routes) {
            if (!(spec.query.firstRoutes & (std::uint64_t{1} << first))
                || !(spec.query.secondRoutes & (std::uint64_t{1} << second)))
                continue;
            const auto value = feasibleDepartures(spec, first, second, metrics);
            if (value)
                result = result ? std::min(*result, *value) : *value;
        }
    return result;
}
inline void verifyCoverage(const Specification& spec, const Observation& observed) {
    std::size_t index{};
    for (auto first : routes)
        for (auto second : routes)
            if ((spec.query.firstRoutes & (std::uint64_t{1} << first))
                && (spec.query.secondRoutes & (std::uint64_t{1} << second))) {
                if (observed.probes[index++] != std::array<std::size_t, 2>{first, second})
                    throw std::runtime_error("route envelope coverage/order changed");
            }
    if (observed.calls != index || !observed.returned || !observed.estimate.complete)
        throw std::runtime_error("route envelope minimum omitted a permitted route pair");
}
inline void prefixes(const Specification& spec, const Observation& observed, Metrics& metrics) {
    for (std::size_t budget = 0; budget < observed.work; ++budget)
        for (auto status : {rgn::PathStatus::budgetExceeded, rgn::PathStatus::cancelled}) {
            const auto stopped = execute(spec, budget, status);
            if (stopped.returned || stopped.refusal != status || stopped.work != budget)
                throw std::runtime_error("incomplete route traversal published a certificate");
            ++metrics.prefixes;
        }
}
inline void verifyCase(const Specification& spec, Metrics& metrics) {
    const auto observed = execute(spec);
    verifyCoverage(spec, observed);
    const auto feasible = feasibleMinimum(spec, metrics);
    if (feasible && (!observed.estimate.cost || *observed.estimate.cost > *feasible))
        throw std::runtime_error("complete route envelope exceeds canonical feasible objective");
    if (metrics.cases % 257 == 0)
        prefixes(spec, observed, metrics);
    ++metrics.cases;
    metrics.probes += observed.calls;
    metrics.corners += observed.corners;
    metrics.empty += !observed.estimate.cost;
}
inline void objectiveAxes(Specification spec, Metrics& metrics) {
    for (auto exponent : {0, 500, 1000})
        for (bool reverse : {false, true}) {
            spec.exponent = exponent;
            spec.query.a = reverse ? 63U : 0U;
            spec.query.b = reverse ? 19U : 1U;
            verifyCase(spec, metrics);
        }
}
inline void geometryAxes(Specification spec, Metrics& metrics) {
    for (std::size_t unary = 0; unary < 4; ++unary)
        for (std::size_t topology = 0; topology < 3; ++topology) {
            spec.unary = unary;
            spec.topology = topology;
            objectiveAxes(spec, metrics);
        }
}
inline void minimumAxes(Specification spec, Metrics& metrics) {
    for (std::size_t a = 0; a <= (std::has_single_bit(spec.query.firstRoutes) ? spec.maximum : 0);
         ++a)
        for (std::size_t b = 0;
             b <= (std::has_single_bit(spec.query.secondRoutes) ? spec.maximum : 0);
             ++b) {
            spec.query.firstTick = a;
            spec.query.secondTick = b;
            geometryAxes(spec, metrics);
        }
}
inline void maskAxes(std::size_t maximum, Metrics& metrics) {
    for (unsigned first = 1; first < 8; ++first)
        for (unsigned second = 1; second < 8; ++second)
            minimumAxes({{0, 1, routeMask(first), routeMask(second), 0, 0}, maximum, 0, 0, 0},
                        metrics);
}
inline void scalarCutoffRegression() {
    const CbsRoutePairQuery query{0, 1, (std::uint64_t{1} << 63) | 1, 1, 0, 0};
    std::size_t calls{};
    const auto oracle = [&](Option first, Option second, double ceiling) {
        ++calls;
        if (!std::isinf(ceiling))
            throw std::runtime_error("route envelope reused a scalar cutoff");
        return CbsFixedPairEnvelopeEstimate{
            {first.route == 0 ? 1. : 2., first.route != 0},
            CbsPairDepartureEnvelope{{first, second}, first.route == 0 ? 1000U : 0U, 1001}};
    };
    const auto objective = [](std::size_t, std::size_t, const CbsPairDepartureCorner& corner) {
        return (corner.first.route == 0 ? 1. : 2.)
               + static_cast<double>(corner.first.tick + corner.second.tick);
    };
    const auto result = CbsRoutePairEnvelopeMinimum{}(query, oracle, objective);
    if (!result.complete || result.cost != 2. || calls != 2)
        throw std::runtime_error("scalar pruning suppressed a better whole-objective envelope");
}
inline void incompleteCoverage() {
    const CbsRoutePairQuery query{0, 1, 7, 1, 0, 0};
    for (std::size_t missing = 0; missing < 3; ++missing)
        for (std::size_t scalar = 0; scalar < 3; ++scalar) {
            std::size_t calls{};
            const auto oracle = [&](Option first, Option second, double) {
                ++calls;
                return first.route == missing
                           ? CbsFixedPairEnvelopeEstimate{{scalar ? std::optional<double>{0.}
                                                                  : std::nullopt,
                                                           scalar == 2},
                                                          std::nullopt}
                           : CbsFixedPairEnvelopeEstimate{
                                 {0., false}, CbsPairDepartureEnvelope{{first, second}, 0, 1}};
            };
            const auto objective = [](std::size_t, std::size_t, const CbsPairDepartureCorner&) {
                return 1.;
            };
            const auto result = CbsRoutePairEnvelopeMinimum{}(query, oracle, objective);
            if (result.complete || result.cost || calls != 3)
                throw std::runtime_error("unknown route pair was published as complete or noPath");
        }
}
inline void fullWidthCoverage() {
    const CbsRoutePairQuery query{63, 19, ~std::uint64_t{0}, ~std::uint64_t{0}, 0, 0};
    std::size_t calls{};
    const auto oracle = [&](Option, Option, double) {
        ++calls;
        return CbsFixedPairEnvelopeEstimate{};
    };
    const auto objective = [](std::size_t, std::size_t, const CbsPairDepartureCorner&) {
        throw std::runtime_error("exact empty route windows reached objective");
        return 0.;
    };
    const auto result = CbsRoutePairEnvelopeMinimum{}(query, oracle, objective);
    if (!result.complete || result.cost || calls != 4096)
        throw std::runtime_error("full-width route masks lost exact empty coverage");
}
inline void allocationRefusal() {
    const CbsRoutePairQuery query{0, 1, 1, 1, 0, 0};
    const auto refused = [](Option, Option, double) -> CbsFixedPairEnvelopeEstimate {
        throw std::bad_alloc{};
    };
    const auto objective = [](std::size_t, std::size_t, const CbsPairDepartureCorner&) {
        return 0.;
    };
    bool caught{};
    try {
        static_cast<void>(CbsRoutePairEnvelopeMinimum{}(query, refused, objective));
    } catch (const std::bad_alloc&) {
        caught = true;
    }
    if (!caught)
        throw std::runtime_error("route oracle allocation refusal was swallowed");
}
inline void verify() {
    scalarCutoffRegression();
    incompleteCoverage();
    fullWidthCoverage();
    allocationRefusal();
    Metrics metrics;
    for (std::size_t maximum : {2U, 4U})
        maskAxes(maximum, metrics);
    if (metrics.cases != 38160 || !metrics.feasible || !metrics.prefixes || !metrics.empty)
        throw std::runtime_error("route envelope validation axis missing");
    std::cout << "route pair envelopes cases=" << metrics.cases << " feasible=" << metrics.feasible
              << " probes=" << metrics.probes << " corners=" << metrics.corners
              << " paid_prefixes=" << metrics.prefixes << " empty=" << metrics.empty << '\n';
}
} // namespace cbs_test::route_pair_envelope
