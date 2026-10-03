#pragma once

#include <rgn/motion/control/cbs/first_conflict.h>
#include <rgn/motion/control/reservation_cbs_option_domain.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <limits>
#include <memory_resource>
#include <optional>
#include <span>
#include <stdexcept>
#include <vector>

namespace cbs_test {
using namespace rgn;
using namespace rgn::coordination_detail;
// Test-only substitution: choose the opposite end of the same certified pair order.
struct LastConflict {
    template <class Context>
    std::optional<CbsConflict> select(Context& context, std::span<const CbsOption> options) const {
        for (std::size_t second = context.count; second-- > 0;)
            for (std::size_t first = second; first-- > 0;)
                if (context.conflict(first, options[first], second, options[second]))
                    return CbsConflict{first, second};
        return std::nullopt;
    }
};
struct WrongResult {
    template <class Context>
    bool select(Context&, std::span<const CbsOption>) const {
        return false;
    }
};
struct BoundProbe {
    using State = std::pmr::vector<unsigned char>;
    std::optional<double> value;
    template <class Context>
    void initialize(Context&, CbsSearchNode<State>&) const {}
    template <class Context>
    std::optional<double> lowerBound(Context&, const CbsSearchNode<State>&) const {
        return value;
    }
    template <class Context>
    CbsBranches<CbsSearchNode<State>>
    split(Context&, const CbsSearchNode<State>&, std::size_t, std::size_t) const {
        throw std::runtime_error("one participant must not split a conflict");
    }
};
inline void boundAdmission() {
    std::size_t admitted{};
    CbsSearchContext context{
        std::size_t{1},
        std::size_t{16},
        admitted,
        std::pmr::get_default_resource(),
        [](std::size_t,
           std::optional<CbsOption>,
           std::span<const CbsFixedOccupancy>,
           std::optional<CbsOption>) { return std::optional<CbsOption>{{0, 0}}; },
        [](std::size_t, CbsOption, std::size_t, CbsOption) { return std::optional<double>{}; },
        [](std::size_t, CbsOption) { return 2.5; },
        [] {},
        [](std::span<const CbsOption>) {}};
    BoundProbe missing;
    if (searchReservationCbs(context, missing, FirstReservationConflict{}).status
            != CbsSearchStatus::exhausted
        || admitted)
        throw std::runtime_error("absent bound was retained in the frontier");
    for (const auto invalid :
         {std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity(), 2.}) {
        BoundProbe domain{invalid};
        bool rejected = false;
        try {
            static_cast<void>(searchReservationCbs(context, domain, FirstReservationConflict{}));
        } catch (const query_detail::QueryFailure& error) {
            rejected = error.status == PathStatus::budgetExceeded;
        }
        if (!rejected || admitted)
            throw std::runtime_error("invalid bound passed common node admission");
    }
    BoundProbe valid{2.5};
    if (searchReservationCbs(context, valid, FirstReservationConflict{}).status
            != CbsSearchStatus::success
        || admitted != 1)
        throw std::runtime_error("valid objective bound lost its unique goal admission");
}
inline void selectionCertificates() {
    std::array<CbsOption, 4> options{{{0, 0}, {1, 2}, {2, 1}, {3, 3}}};
    struct Context {
        std::size_t count{4}, calls{};
        const std::array<CbsOption, 4>& options;
        std::optional<CbsConflict> hit;
        bool cancelled{};
        std::optional<double>
        conflict(std::size_t first, CbsOption a, std::size_t second, CbsOption b) {
            ++calls;
            if (cancelled)
                throw query_detail::QueryFailure(PathStatus::cancelled);
            if (first >= second || a != options[first] || b != options[second])
                throw std::runtime_error("selector changed its borrowed physical options");
            return hit == CbsConflict{first, second} ? std::optional<double>{0.} : std::nullopt;
        }
    } context{4, 0, options, CbsConflict{0, 2}};
    const FirstReservationConflict selector;
    if (selector.select(context, options) != context.hit || context.calls != 2)
        throw std::runtime_error("first conflict order or early exit changed");
    context.calls = 0;
    context.hit.reset();
    if (selector.select(context, options) || context.calls != 6)
        throw std::runtime_error("conflict-free result omitted a pair certificate");
    context.count = 1;
    context.calls = 0;
    if (selector.select(context, std::span<const CbsOption>(options).first(1)) || context.calls)
        throw std::runtime_error("single participant consulted a pair oracle");
    context.count = 4;
    context.cancelled = true;
    bool cancelled = false;
    try {
        static_cast<void>(selector.select(context, options));
    } catch (const query_detail::QueryFailure& error) {
        cancelled = error.status == PathStatus::cancelled;
    }
    if (!cancelled)
        throw std::runtime_error("conflict selector swallowed query cancellation");
}
inline void conflictSelection() {
    auto* memory = std::pmr::get_default_resource();
    std::size_t feasible{};
    // Every four-participant conflict graph, including infeasible departure windows,
    // different physical time units and unary holes. The independent oracle enumerates
    // all departure combinations; neither selector nor the CBS domain computes its result.
    for (unsigned graph = 0; graph < 64; ++graph) {
        const std::size_t maximum = graph % 3 ? 3 : 1;
        const double quantum = graph % 2 ? .5 : 2.;
        const auto unary = [&](std::size_t agent, std::size_t tick) {
            return tick <= maximum && (tick != 1 || (graph + agent) % 5 != 0);
        };
        const auto collision =
            [&](std::size_t first, CbsOption a, std::size_t second, CbsOption b) {
                const auto bit = first * (7 - first) / 2 + second - first - 1;
                return ((graph >> bit) & 1U) && a.tick == b.tick;
            };
        double optimum = std::numeric_limits<double>::infinity();
        for (std::size_t encoded = 0; encoded < 256; ++encoded) {
            std::array<CbsOption, 4> options;
            double cost{};
            bool valid = true;
            for (std::size_t agent = 0; agent < options.size(); ++agent) {
                options[agent].tick = (encoded >> (2 * agent)) & 3U;
                valid = valid && unary(agent, options[agent].tick);
                cost += 1. + double(options[agent].tick) * quantum;
                for (std::size_t previous = 0; previous < agent; ++previous)
                    valid = valid && !collision(previous, options[previous], agent, options[agent]);
            }
            if (valid)
                optimum = std::min(optimum, cost);
        }
        feasible += std::isfinite(optimum);
        std::size_t work{}, admitted{};
        const auto expand = [&] {
            if (++work > 100000)
                throw std::runtime_error("conflict selection exceeded the bounded test work");
        };
        const auto conflict = [&](std::size_t a, CbsOption first, std::size_t b, CbsOption second) {
            expand();
            return collision(a, first, b, second) ? std::optional<double>{0.} : std::nullopt;
        };
        const auto earliest = [&](std::size_t agent,
                                  std::optional<CbsOption> after,
                                  std::span<const CbsFixedOccupancy> fixed,
                                  std::optional<CbsOption> minimum) -> std::optional<CbsOption> {
            const auto start = std::max(after ? after->tick + 1 : 0, minimum ? minimum->tick : 0);
            for (std::size_t tick = start; tick <= maximum; ++tick) {
                expand();
                if (unary(agent, tick) && std::ranges::none_of(fixed, [&](const auto& other) {
                        return other.agent != agent
                               && conflict(std::min(agent, other.agent),
                                           agent < other.agent ? CbsOption{0, tick} : other.option,
                                           std::max(agent, other.agent),
                                           agent < other.agent ? other.option : CbsOption{0, tick});
                    }))
                    return CbsOption{0, tick};
            }
            return std::nullopt;
        };
        CbsSearchContext context{
            std::size_t{4},
            std::size_t{4096},
            admitted,
            memory,
            earliest,
            conflict,
            [&](std::size_t, CbsOption option) { return 1. + double(option.tick) * quantum; },
            expand,
            [](std::span<const CbsOption>) {}};
        static_assert(ReservationCbsConflictSelector<FirstReservationConflict, decltype(context)>);
        static_assert(ReservationCbsConflictSelector<LastConflict, decltype(context)>);
        static_assert(!ReservationCbsConflictSelector<WrongResult, decltype(context)>);
        const auto verify = [&](const auto& selector) {
            admitted = 0;
            ReservationCbsOptionDomain domain;
            const auto result = searchReservationCbs(context, domain, selector);
            if (std::isfinite(optimum)) {
                if (result.status != CbsSearchStatus::success || result.cost != optimum)
                    throw std::runtime_error(
                        "selector substitution lost feasibility or exact optimum");
                if (selector.select(context, result.options))
                    throw std::runtime_error("selector accepted a conflicted solution");
            } else if (result.status != CbsSearchStatus::exhausted)
                throw std::runtime_error("selector accepted an infeasible departure window");
        };
        verify(FirstReservationConflict{});
        verify(LastConflict{});
        if (work == 0)
            throw std::runtime_error("selector lost common work accounting");
    }
    std::cout
        << "selector substitutions=128, exhaustive departure combinations=16384, feasible graphs="
        << feasible << '\n';
}
} // namespace cbs_test
