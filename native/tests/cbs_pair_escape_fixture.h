#pragma once
#include <rgn/motion/control/cbs/pairs/nearest_radial_pair_escape.h>
#include <rgn/motion/control/cbs/pairs/radial_pair_exclusion_bound.h>
#include <rgn/motion/control/cbs/pairs/escape_contract.h>
#include <rgn/planning/core/query_failure.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <optional>
#include <stdexcept>
#include <vector>

#include "cbs_pair_escape_reference.h"
namespace cbs_test::pair_escape {
using Option = rgn::motion_detail::ReservationDepartureOption;
struct Specification {
    std::size_t maximum{}, firstTick{}, secondTick{}, left{}, right{}, topology{};
    int exponent{};
    bool reverse{};
    double ceiling{};
    bool blocked(std::size_t first, std::size_t second) const {
        const auto displacement =
            static_cast<std::int64_t>(first) - static_cast<std::int64_t>(second)
            - static_cast<std::int64_t>(firstTick) + static_cast<std::int64_t>(secondTick);
        return topology == 2
               || (displacement >= -static_cast<std::int64_t>(left)
                   && displacement <= static_cast<std::int64_t>(right))
               || (topology == 1 && displacement % 3 == 0);
    }
    double arrival(std::size_t actor, Option option) const {
        return std::ldexp(actor == 0 ? 1. : 1.25, exponent)
               + std::ldexp(static_cast<double>(option.tick), exponent - 5);
    }
    Option first() const {
        return {reverse ? 63U : 0U, firstTick};
    }
    Option second() const {
        return {reverse ? 0U : 63U, secondTick};
    }
};
struct Observation {
    rgn::coordination_detail::CbsPairEscapeEstimate estimate;
    std::vector<std::array<std::size_t, 6>> trace;
    std::size_t work{};
    std::optional<rgn::PathStatus> refusal;
};
template <class Strategy>
Observation execute(const Specification& spec,
                    const Strategy& strategy,
                    std::size_t budget,
                    rgn::PathStatus stop = rgn::PathStatus::budgetExceeded) {
    Observation result;
    const auto expand = [&] {
        result.trace.push_back({0, result.work, 0, 0, 0, 0});
        if (result.work == budget)
            throw rgn::query_detail::QueryFailure(stop);
        ++result.work;
    };
    const auto cost = [&](std::size_t actor, Option option) {
        result.trace.push_back({1, actor, option.route, option.tick, 0, 0});
        return spec.arrival(actor, option);
    };
    const auto conflict = [&](std::size_t a, Option first, std::size_t b, Option second) {
        result.trace.push_back({2, a, first.route, first.tick, second.route, second.tick});
        if (b != 1 || a != 0 || first.route != spec.first().route
            || second.route != spec.second().route)
            throw std::runtime_error("radial escape lost route/actor identity");
        return spec.blocked(first.tick, second.tick) ? std::optional<double>{0.} : std::nullopt;
    };
    using Expand = decltype(expand);
    using Cost = decltype(cost);
    using Conflict = decltype(conflict);
    struct Context {
        Expand expand;
        Cost cost;
        Conflict conflict;
    };
    Context context{expand, cost, conflict};
    try {
        const auto value =
            strategy(context, 0, 1, spec.first(), spec.second(), spec.maximum, spec.ceiling);
        if constexpr (rgn::coordination_detail::CbsPairEscapeStrategy<Strategy, Context>)
            result.estimate = value;
        else
            result.estimate.scalar = value;
    } catch (const rgn::query_detail::QueryFailure& failure) {
        result.refusal = failure.status;
    }
    return result;
}
inline void sameScalar(const Observation& first, const Observation& second) {
    if (first.trace != second.trace || first.work != second.work || first.refusal != second.refusal
        || first.estimate.scalar.cost.has_value() != second.estimate.scalar.cost.has_value()
        || first.estimate.scalar.exact != second.estimate.scalar.exact)
        throw std::runtime_error("radial scalar value/control/trace changed");
    if (first.estimate.scalar.cost
        && std::bit_cast<std::uint64_t>(*first.estimate.scalar.cost)
               != std::bit_cast<std::uint64_t>(*second.estimate.scalar.cost))
        throw std::runtime_error("radial scalar payload changed");
}
inline double wholeObjective(const Specification& spec, std::size_t first, std::size_t second) {
    double value{};
    // Heterogeneous whole-objective embedding; the actor positions follow the
    // transform/order axis, without production fixture-specific decisions.
    const std::size_t a = spec.reverse ? 12U : 0U, b = spec.reverse ? 23U : 1U;
    for (std::size_t actor = 0; actor < 24; ++actor) {
        const double cost = actor == a ? spec.arrival(0, {spec.first().route, first})
                            : actor == b
                                ? spec.arrival(1, {spec.second().route, second})
                                : std::ldexp(1.125, spec.exponent - static_cast<int>(actor % 12));
        value += cost;
    }
    return value;
}
inline double cornerFloor(const Specification& spec, std::size_t radius) {
    double lower = std::numeric_limits<double>::infinity();
    if (!radius || radius > spec.maximum)
        throw std::runtime_error("invalid radial departure certificate");
    if (radius <= spec.maximum - spec.firstTick)
        lower = wholeObjective(spec, spec.firstTick + radius, spec.secondTick);
    if (radius <= spec.maximum - spec.secondTick)
        lower = std::min(lower, wholeObjective(spec, spec.firstTick, spec.secondTick + radius));
    return lower;
}
inline void feasibleCorner(const Specification& spec,
                           std::size_t radius,
                           std::size_t first,
                           std::size_t second,
                           double lower) {
    if (first - spec.firstTick < radius && second - spec.secondTick < radius)
        throw std::runtime_error("feasible schedule outside certified lower orthants");
    if (lower > wholeObjective(spec, first, second))
        throw std::runtime_error("canonical corner floor exceeds feasible objective");
}
inline std::size_t verifyEnvelope(const Specification& spec, const Observation& observation) {
    const auto radius = observation.estimate.radius;
    std::size_t feasible{};
    const double lower = radius ? cornerFloor(spec, *radius) : 0.;
    for (std::size_t first = spec.firstTick; first <= spec.maximum; ++first)
        for (std::size_t second = spec.secondTick; second <= spec.maximum; ++second) {
            if (spec.blocked(first, second))
                continue;
            ++feasible;
            if (radius)
                feasibleCorner(spec, *radius, first, second, lower);
        }
    if (!radius && (feasible || observation.estimate.scalar.cost))
        throw std::runtime_error("exact radial exhaustion lost a feasible schedule");
    return feasible;
}
struct Metrics {
    std::size_t cases{}, feasible{}, prefixes{}, partial{};
};
inline void verifyCase(const Specification& spec, Metrics& metrics) {
    using namespace rgn::coordination_detail;
    const auto limit = std::numeric_limits<std::size_t>::max();
    const auto legacy = execute(spec, CbsLegacyRadialPairExclusionBound{}, limit);
    const auto envelope = execute(spec, CbsNearestRadialPairEscape{}, limit);
    const auto scalar = execute(spec, CbsRadialPairExclusionBound{}, limit);
    sameScalar(legacy, envelope);
    sameScalar(legacy, scalar);
    metrics.feasible += verifyEnvelope(spec, envelope);
    metrics.partial += !envelope.estimate.scalar.exact;
    for (std::size_t budget = 0; budget < legacy.work; ++budget)
        for (auto stop : {rgn::PathStatus::budgetExceeded, rgn::PathStatus::cancelled}) {
            sameScalar(execute(spec, CbsLegacyRadialPairExclusionBound{}, budget, stop),
                       execute(spec, CbsNearestRadialPairEscape{}, budget, stop));
            ++metrics.prefixes;
        }
    ++metrics.cases;
}
inline void numericAxes(Specification spec, Metrics& metrics) {
    for (int exponent : {0, 500, 1000})
        for (bool reverse : {false, true})
            for (bool capped : {false, true}) {
                spec.exponent = exponent;
                spec.reverse = reverse;
                spec.ceiling = capped
                                   ? spec.arrival(0, spec.first()) + spec.arrival(1, spec.second())
                                   : std::numeric_limits<double>::infinity();
                verifyCase(spec, metrics);
            }
}
inline void topologyAxes(Specification spec, Metrics& metrics) {
    for (std::size_t left : {0U, 1U, 3U})
        for (std::size_t right : {0U, 1U, 3U})
            for (std::size_t topology : {0U, 1U, 2U}) {
                spec.left = left;
                spec.right = right;
                spec.topology = topology;
                numericAxes(spec, metrics);
            }
}
inline void windowAxes(std::size_t maximum, Metrics& metrics) {
    for (std::size_t first = 0; first <= maximum; ++first)
        for (std::size_t second = 0; second <= maximum; ++second)
            topologyAxes(Specification{maximum, first, second}, metrics);
}
inline void verify() {
    Metrics metrics;
    for (std::size_t maximum : {0U, 1U, 3U, 7U})
        windowAxes(maximum, metrics);
    if (metrics.cases != 27540 || !metrics.feasible || !metrics.partial || !metrics.prefixes)
        throw std::runtime_error("radial envelope validation axis missing");
    std::cout << "radial envelopes cases=" << metrics.cases << " feasible=" << metrics.feasible
              << " paid_prefixes=" << metrics.prefixes << " partial=" << metrics.partial << '\n';
}
} // namespace cbs_test::pair_escape
