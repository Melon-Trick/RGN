#pragma once
#include <rgn/motion/control/cbs/first_conflict.h>
#include <rgn/motion/control/reservation_cbs_option_domain.h>
#include <rgn/motion/control/reservation_cbs_search.h>
#include <rgn/planning/coordination/frontier/binary_heap_factory.h>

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

#include "cbs_departure_graph_fixture.h"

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
    std::optional<double> prepare(Context&, const CbsSearchNode<State>&) const {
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
    static_assert(!ReservationCbsConflictSelector<WrongResult, decltype(context)>);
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
template <class OpenFactory = CbsBinaryHeapOpenFactory>
void conflictSelection(const OpenFactory& factory = {}) {
    std::size_t feasible{};
    for (unsigned graph = 0; graph < 64; ++graph)
        feasible += departure_graph::run(factory, graph, LastConflict{});
    std::cout
        << "selector substitutions=128, exhaustive departure combinations=16384, feasible graphs="
        << feasible << '\n';
}

} // namespace cbs_test
