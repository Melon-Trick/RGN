#pragma once
#include <rgn/motion/control/cbs/difference_bounds/bounded_int16.h>
#include <rgn/motion/control/cbs/difference_bounds/bounded_int8.h>
#include <rgn/motion/control/cbs/difference_bounds/zero_diagonal.h>
#include <rgn/motion/control/cbs/relative_bands/delay_bands.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_failure.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <memory_resource>
#include <span>
#include <stdexcept>
#include <vector>

#include "cbs_closed_influence_fixture.h"

namespace cbs_test::departure_propagation {
using namespace rgn::coordination_detail;
inline void require(bool valid, const char* message) {
    if (!valid)
        throw std::runtime_error(message);
}
inline auto admissibleSchedules(const closed_influence::Matrix& matrix,
                                const std::array<unsigned, 3>& allowed) {
    auto feasible = closed_influence::leaves(matrix, 6, std::vector<std::size_t>(3));
    std::erase_if(feasible, [&](const auto& schedule) {
        for (std::size_t agent = 0; agent < 3; ++agent)
            if (!(allowed[agent] & (1U << schedule[agent])))
                return true;
        return false;
    });
    return feasible;
}
inline bool raiseAllowed(std::size_t& tick, std::size_t minimum, unsigned allowed) {
    while (minimum <= 6 && !(allowed & (1U << minimum)))
        ++minimum;
    if (minimum > 6)
        return false;
    tick = minimum;
    return true;
}
template <class View>
void install(const View& view, const closed_influence::Matrix& matrix) {
    for (std::size_t from = 0; from < matrix.count; ++from)
        for (std::size_t to = 0; to < matrix.count; ++to)
            view.set(from, to, matrix.get(from, to));
}
template <class Layout>
void exhaustive(const Layout& layout) {
    constexpr std::size_t count = 3, cap = 6;
    for (std::size_t seed = 0; seed < 128; ++seed) {
        const auto matrix = closed_influence::generatedMatrix(count, cap, seed);
        std::array<unsigned, count> allowed{};
        for (std::size_t agent = 0; agent < count; ++agent)
            allowed[agent] = 1U | static_cast<unsigned>((seed * 37 + agent * 19) & 127U);
        const auto feasible = admissibleSchedules(matrix, allowed);
        ReservationDelayBands bands(count, cap, std::pmr::get_default_resource());
        std::pmr::vector<typename Layout::Storage> values;
        bands.initialize(values, layout);
        const auto view = layout.view(values, count);
        install(view, matrix);
        std::array<std::size_t, count> ticks{};
        std::size_t work{};
        const bool result = bands.propagate(
            view,
            [&](std::size_t agent) { return ticks[agent]; },
            [&](std::size_t agent, std::size_t minimum) {
                return raiseAllowed(ticks[agent], minimum, allowed[agent]);
            },
            [&] { ++work; });
        require(result == !feasible.empty(), "unary holes changed finite feasibility");
        if (result) {
            const auto expected = closed_influence::componentMinimum(feasible, count, cap);
            require(std::ranges::equal(ticks, expected),
                    "propagation differs from independently enumerated least schedule");
        }
        require(work > 0, "difference edges must remain charged");
    }
}
template <class Ticks>
void refusedSweep(const ReservationDelayBands& bands,
                  std::span<ReservationDifferenceBound> bounds,
                  Ticks& ticks,
                  rgn::PathStatus status) {
    ticks.fill(0);
    std::size_t work{};
    bool refused{};
    try {
        static_cast<void>(bands.propagate(
            bounds,
            [&](std::size_t agent) { return ticks[agent]; },
            [&](std::size_t agent, std::size_t minimum) {
                ticks[agent] = minimum;
                return true;
            },
            [&] {
                if (++work == 17)
                    throw rgn::query_detail::QueryFailure(status);
            }));
    } catch (const rgn::query_detail::QueryFailure& error) {
        refused = error.status == status;
    }
    require(refused && work == 17, "edge admission must propagate the typed refusal");
}
inline void oneSweep() {
    constexpr std::size_t count = 24, cap = 32;
    ReservationDelayBands bands(count, cap, std::pmr::get_default_resource());
    std::pmr::vector<ReservationDifferenceBound> bounds;
    bands.initialize(bounds);
    // Closed chain, tested in both participant orders. No unary hole is present.
    for (bool reversed : {false, true}) {
        const auto position = [&](std::size_t agent) {
            return reversed ? count - 1 - agent : agent;
        };
        for (std::size_t from = 0; from < count; ++from)
            for (std::size_t to = 0; to < count; ++to)
                bounds[from * count + to] =
                    static_cast<ReservationDifferenceBound>(position(to))
                    - static_cast<ReservationDifferenceBound>(position(from));
        std::array<std::size_t, count> ticks{};
        std::size_t work{};
        const bool result = bands.propagate(
            bounds,
            [&](std::size_t agent) { return ticks[agent]; },
            [&](std::size_t agent, std::size_t minimum) {
                ticks[agent] = minimum;
                return true;
            },
            [&] { ++work; });
        require(result && work == count * count,
                "closed matrix without unary jumps must require only one charged sweep");
        for (std::size_t agent = 0; agent < count; ++agent)
            require(ticks[agent] == position(agent), "one-sweep chain schedule changed");
        for (auto status : {rgn::PathStatus::cancelled, rgn::PathStatus::budgetExceeded})
            refusedSweep(bands, bounds, ticks, status);
    }
    std::cout << "departure_sweeps=2 charged_edges_per_sweep=576 typed_refusals=4\n";
}
inline void verify() {
    exhaustive(ReservationDenseDifferenceBoundsLayout{});
    exhaustive(ReservationZeroDiagonalDifferenceBoundsLayout{});
    exhaustive(ReservationBoundedInt8DifferenceBoundsLayout{});
    exhaustive(ReservationBoundedInt16DifferenceBoundsLayout{});
    oneSweep();
    std::cout << "departure_unary_holes=512 layouts=4 independent_schedules=enumerated\n";
}
} // namespace cbs_test::departure_propagation
