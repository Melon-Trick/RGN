#pragma once
#include <rgn/motion/control/cbs/pairs/fixed_route_pair_cost_bound.h>
#include <rgn/motion/control/cbs/pairs/fixed_route_pair_envelope.h>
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
#include <span>
#include <stdexcept>
#include <vector>

#include "cbs_fixed_pair_envelope_reference.h"
namespace cbs_test::fixed_pair_envelope {
using Option = rgn::motion_detail::ReservationDepartureOption;
struct Specification {
    std::size_t maximum{}, firstTick{}, secondTick{}, unary{}, left{}, right{}, topology{};
    int exponent{};
    bool reverse{};
    std::size_t ceiling{};
    std::size_t a() const {
        return reverse ? 23U : 0U;
    }
    std::size_t b() const {
        return reverse ? 19U : 1U;
    }
    Option first() const {
        return {reverse ? 63U : 0U, firstTick};
    }
    Option second() const {
        return {reverse ? 0U : 63U, secondTick};
    }
    bool allowed(std::size_t actor, std::size_t tick) const {
        if ((unary == 2 && actor == a()) || (unary == 3 && actor == b()))
            return false;
        return unary != 1 || tick % 2 == (actor == a() ? 0U : 1U);
    }
    std::optional<std::size_t> earliest(std::size_t actor, std::size_t minimum) const {
        for (auto tick = minimum; tick <= maximum; ++tick)
            if (allowed(actor, tick))
                return tick;
        return std::nullopt;
    }
    bool blocked(std::size_t firstValue, std::size_t secondValue) const {
        const auto firstMinimum = earliest(a(), firstTick),
                   secondMinimum = earliest(b(), secondTick);
        if (!firstMinimum || !secondMinimum)
            return true;
        const auto displacement =
            static_cast<std::int64_t>(firstValue) - static_cast<std::int64_t>(secondValue)
            - static_cast<std::int64_t>(*firstMinimum) + static_cast<std::int64_t>(*secondMinimum);
        return topology == 2
               || (displacement >= -static_cast<std::int64_t>(left)
                   && displacement <= static_cast<std::int64_t>(right))
               || (topology == 1 && displacement % 3 == 0);
    }
    double arrival(std::size_t actor, Option option) const {
        return std::ldexp(actor == a() ? 1. : 1.25, exponent)
               + std::ldexp(static_cast<double>(option.tick), exponent - 5);
    }
    double cutoff() const {
        const double base = arrival(a(), first()) + arrival(b(), second());
        switch (ceiling) {
            case 0:
                return 0.;
            case 1:
                return base;
            case 2:
                return base + std::ldexp(1., exponent - 5);
            default:
                return std::numeric_limits<double>::infinity();
        }
    }
};
struct Observation {
    rgn::coordination_detail::CbsFixedPairEnvelopeEstimate estimate;
    std::vector<std::array<std::size_t, 6>> trace;
    std::size_t work{};
    std::optional<rgn::PathStatus> refusal;
};
template <class Strategy>
Observation execute(const Specification& spec,
                    const Strategy& strategy,
                    std::size_t budget,
                    rgn::PathStatus stop = rgn::PathStatus::budgetExceeded) {
    using namespace rgn::coordination_detail;
    Observation result;
    const auto expand = [&] {
        result.trace.push_back({0, result.work, 0, 0, 0, 0});
        if (result.work == budget)
            throw rgn::query_detail::QueryFailure(stop);
        ++result.work;
    };
    const auto earliest = [&](std::size_t actor,
                              std::optional<Option> after,
                              std::span<const CbsFixedOccupancy> fixed,
                              std::optional<Option> minimum,
                              std::optional<std::size_t> route =
                                  std::nullopt) -> std::optional<Option> {
        if (after || !fixed.empty() || !minimum || route != minimum->route)
            throw std::runtime_error("fixed pair unary query changed");
        result.trace.push_back({3, actor, minimum->route, minimum->tick, *route, 0});
        for (auto tick = minimum->tick; tick <= spec.maximum; ++tick) {
            expand();
            if (spec.allowed(actor, tick))
                return Option{*route, tick};
        }
        return std::nullopt;
    };
    const auto cost = [&](std::size_t actor, Option option) {
        result.trace.push_back({1, actor, option.route, option.tick, 0, 0});
        return spec.arrival(actor, option);
    };
    const auto conflict = [&](std::size_t a, Option first, std::size_t b, Option second) {
        result.trace.push_back({2, a, first.route, first.tick, second.route, second.tick});
        if (a != spec.a() || b != spec.b() || first.route != spec.first().route
            || second.route != spec.second().route)
            throw std::runtime_error("fixed pair lost actor/route identity");
        return spec.blocked(first.tick, second.tick) ? std::optional<double>{0.} : std::nullopt;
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
    try {
        const auto value = strategy(
            context, spec.a(), spec.b(), spec.first(), spec.second(), spec.maximum, spec.cutoff());
        if constexpr (CbsFixedPairEnvelopeStrategy<Strategy, Context>)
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
        throw std::runtime_error("fixed pair scalar value/control/trace changed");
    if (first.estimate.scalar.cost
        && std::bit_cast<std::uint64_t>(*first.estimate.scalar.cost)
               != std::bit_cast<std::uint64_t>(*second.estimate.scalar.cost))
        throw std::runtime_error("fixed pair scalar payload changed");
}
inline double wholeObjective(const Specification& spec, Option first, Option second) {
    double value{};
    for (std::size_t actor = 0; actor < 24; ++actor)
        value += actor == spec.a() ? spec.arrival(actor, first)
                 : actor == spec.b()
                     ? spec.arrival(actor, second)
                     : std::ldexp(1.125, spec.exponent - static_cast<int>(actor % 12));
    return value;
}
inline double cornerFloor(const Specification& spec,
                          const rgn::coordination_detail::CbsPairDepartureEnvelope& envelope) {
    double lower = std::numeric_limits<double>::infinity();
    for (const auto& corner : envelope.lowerCorners())
        if (corner)
            lower = std::min(lower, wholeObjective(spec, corner->first, corner->second));
    return lower;
}
inline void feasibleCorner(const Specification& spec,
                           const rgn::coordination_detail::CbsPairDepartureEnvelope& envelope,
                           Option first,
                           Option second,
                           double lower) {
    bool dominated{};
    for (const auto& corner : envelope.lowerCorners())
        if (corner && first.tick >= corner->first.tick && second.tick >= corner->second.tick)
            dominated = true;
    if (!dominated || lower > wholeObjective(spec, first, second))
        throw std::runtime_error("fixed pair envelope exceeds canonical feasible objective");
}
inline void verifyIdentity(const Specification& spec,
                           const rgn::coordination_detail::CbsPairDepartureEnvelope& envelope) {
    const auto first = spec.earliest(spec.a(), spec.firstTick),
               second = spec.earliest(spec.b(), spec.secondTick);
    if (!first || !second || envelope.maximum != spec.maximum
        || envelope.base.first.route != spec.first().route
        || envelope.base.second.route != spec.second().route || envelope.base.first.tick != *first
        || envelope.base.second.tick != *second)
        throw std::runtime_error("fixed envelope lost admitted routes/window/unary minima");
}
inline std::size_t verifyEnvelope(const Specification& spec, const Observation& observation) {
    const auto& envelope = observation.estimate.envelope;
    if (envelope)
        verifyIdentity(spec, *envelope);
    std::size_t feasible{};
    const double lower = envelope ? cornerFloor(spec, *envelope) : 0.;
    for (auto first = spec.firstTick; first <= spec.maximum; ++first)
        for (auto second = spec.secondTick; second <= spec.maximum; ++second) {
            if (!spec.allowed(spec.a(), first) || !spec.allowed(spec.b(), second)
                || spec.blocked(first, second))
                continue;
            ++feasible;
            if (envelope)
                feasibleCorner(spec,
                               *envelope,
                               {spec.first().route, first},
                               {spec.second().route, second},
                               lower);
        }
    if (!envelope && (feasible || observation.estimate.scalar.cost))
        throw std::runtime_error("fixed pair exhaustion lost feasible departure");
    return feasible;
}
struct Metrics {
    std::size_t cases{}, feasible{}, prefixes{}, partial{}, unary{}, delayed{}, radialPartial{};
};
inline void verifyCase(const Specification& spec, Metrics& metrics) {
    using namespace rgn::coordination_detail;
    const auto limit = std::numeric_limits<std::size_t>::max();
    const auto legacy = execute(spec, LegacyFixedRoutePairBound{}, limit);
    const auto scalar = execute(spec, CbsFixedRoutePairCostBound{}, limit);
    const auto envelope = execute(spec, CbsFixedRoutePairEnvelope{}, limit);
    sameScalar(legacy, scalar);
    sameScalar(legacy, envelope);
    metrics.feasible += verifyEnvelope(spec, envelope);
    metrics.partial += !envelope.estimate.scalar.exact;
    if (envelope.estimate.envelope) {
        metrics.unary += envelope.estimate.envelope->radius == 0;
        metrics.delayed += envelope.estimate.envelope->radius != 0;
        metrics.radialPartial +=
            envelope.estimate.envelope->radius != 0 && !envelope.estimate.scalar.exact;
    }
    for (std::size_t budget = 0; budget < legacy.work; ++budget)
        for (auto stop : {rgn::PathStatus::budgetExceeded, rgn::PathStatus::cancelled}) {
            const auto before = execute(spec, LegacyFixedRoutePairBound{}, budget, stop);
            sameScalar(before, execute(spec, CbsFixedRoutePairCostBound{}, budget, stop));
            sameScalar(before, execute(spec, CbsFixedRoutePairEnvelope{}, budget, stop));
            ++metrics.prefixes;
        }
    ++metrics.cases;
}
inline void numericAxes(Specification spec, Metrics& metrics) {
    for (int exponent : {0, 500, 1000})
        for (bool reverse : {false, true})
            for (std::size_t ceiling = 0; ceiling < 4; ++ceiling) {
                spec.exponent = exponent;
                spec.reverse = reverse;
                spec.ceiling = ceiling;
                verifyCase(spec, metrics);
            }
}
inline void geometryAxes(Specification spec, Metrics& metrics) {
    for (std::size_t unary = 0; unary < 4; ++unary)
        for (std::size_t left : {0U, 2U})
            for (std::size_t right : {0U, 2U})
                for (std::size_t topology = 0; topology < 3; ++topology) {
                    spec.unary = unary;
                    spec.left = left;
                    spec.right = right;
                    spec.topology = topology;
                    numericAxes(spec, metrics);
                }
}
inline void windowAxes(std::size_t maximum, Metrics& metrics) {
    for (std::size_t first = 0; first <= maximum; ++first)
        for (std::size_t second = 0; second <= maximum; ++second)
            geometryAxes(Specification{maximum, first, second}, metrics);
}
struct AlternateEscape {
    std::size_t* calls;
    rgn::coordination_detail::CbsPairEscapeEstimate value;
    template <class Context>
    auto operator()(
        Context& context, std::size_t, std::size_t, Option, Option, std::size_t, double) const {
        context.expand();
        ++*calls;
        return value;
    }
};
inline void substitution() {
    using namespace rgn::coordination_detail;
    const std::array<CbsPairEscapeEstimate, 4> estimates{
        CbsPairEscapeEstimate{{0., false}, std::nullopt},
        CbsPairEscapeEstimate{{std::nullopt, false}, std::nullopt},
        CbsPairEscapeEstimate{{0., false}, 1},
        CbsPairEscapeEstimate{{std::nullopt, true}, std::nullopt}};
    for (std::size_t index = 0; index < estimates.size(); ++index) {
        Specification spec;
        spec.maximum = 5;
        spec.ceiling = 3;
        spec.topology = index == 3 ? 2 : 0;
        std::size_t calls{};
        const CbsFixedRoutePairEnvelope<AlternateEscape> strategy{
            AlternateEscape{&calls, estimates[index]}};
        const auto result = execute(spec, strategy, std::numeric_limits<std::size_t>::max());
        if (calls != 1 || result.work != 3
            || result.estimate.scalar.cost != estimates[index].scalar.cost
            || result.estimate.scalar.exact != estimates[index].scalar.exact)
            throw std::runtime_error("fixed envelope substitution changed scalar/control");
        static_cast<void>(verifyEnvelope(spec, result));
        for (std::size_t budget = 0; budget < result.work; ++budget) {
            const auto prefix = execute(spec, strategy, budget, rgn::PathStatus::cancelled);
            if (prefix.refusal != rgn::PathStatus::cancelled || prefix.estimate.envelope)
                throw std::runtime_error("fixed envelope published across failed admission");
        }
    }
}
inline void maximumWindow() {
    using namespace rgn::coordination_detail;
    const auto maximum = std::numeric_limits<std::size_t>::max();
    const CbsPairDepartureEnvelope envelope{{{63, maximum}, {0, 0}}, maximum, maximum};
    const auto corners = envelope.lowerCorners();
    if (corners[0] || !corners[1] || corners[1]->first.tick != maximum
        || corners[1]->second.tick != maximum || corners[1]->first.route != 63)
        throw std::runtime_error("departure corner wrapped a full-width window");
}
inline void verify() {
    substitution();
    maximumWindow();
    Metrics metrics;
    for (std::size_t maximum : {0U, 2U, 5U})
        windowAxes(maximum, metrics);
    if (metrics.cases != 52992 || !metrics.feasible || !metrics.prefixes || !metrics.partial
        || !metrics.unary || !metrics.delayed || !metrics.radialPartial)
        throw std::runtime_error("fixed pair envelope validation axis missing");
    std::cout << "fixed pair envelopes cases=" << metrics.cases << " feasible=" << metrics.feasible
              << " paid_prefixes=" << metrics.prefixes << " partial=" << metrics.partial
              << " unary=" << metrics.unary << " delayed=" << metrics.delayed
              << " radial_partial=" << metrics.radialPartial << '\n';
}
} // namespace cbs_test::fixed_pair_envelope
