#pragma once
#include <rgn/motion/control/cbs/conflict_selection/configured.h>
#include <rgn/motion/control/cbs/search/algorithms.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

#include "cbs_conflict_rank_selector_fixture.h"
#include "cbs_departure_graph_fixture.h"
#include "cbs_node_retention_fixture.h"
namespace cbs_test::conflict_rank {
struct SearchMetrics {
    CbsSearchStatus status{};
    double cost{};
    std::vector<CbsOption> options;
    std::size_t work{}, admitted{}, peak{}, allocations{};
    bool operator==(const SearchMetrics&) const = default;
};
inline SearchMetrics graph(unsigned bits,
                           double scale,
                           const NavigationReservationCbsSettings& settings,
                           bool configured) {
    const departure_graph::Graph input(bits, scale);
    departure_graph::Callbacks callbacks{input};
    std::size_t admitted{};
    node_retention::Memory memory;
    SearchMetrics measured;
    {
        CbsSearchContext context{
            std::size_t{4},
            std::size_t{4096},
            admitted,
            &memory,
            [&](std::size_t actor,
                std::optional<CbsOption> after,
                std::span<const CbsFixedOccupancy> fixed,
                std::optional<CbsOption> minimum) {
                return callbacks.earliest(actor, after, fixed, minimum);
            },
            [&](std::size_t first, CbsOption a, std::size_t second, CbsOption b) {
                return callbacks.conflict(first, a, second, b);
            },
            [&](std::size_t, CbsOption option) { return input.objective(option); },
            [&] { callbacks.expand(); },
            [](std::span<const CbsOption>) {}};
        ReservationCbsOptionDomain domain;
        const auto result =
            configured ? searchConfiguredReservationCbs(
                             context, domain, CbsConfiguredConflictSelector(settings), settings)
                       : searchConfiguredReservationCbs(
                             context, domain, FirstReservationConflict{}, settings);
        measured = {result.status,
                    result.cost,
                    {result.options.begin(), result.options.end()},
                    callbacks.work,
                    admitted,
                    memory.peak,
                    memory.calls};
    }
    require(memory.live == 0);
    return measured;
}
inline void physical(const departure_graph::Graph& input, const SearchMetrics& result) {
    for (std::size_t first = 0; first < 4; ++first) {
        require(input.unary(first, result.options[first].tick));
        for (std::size_t second = first + 1; second < 4; ++second)
            require(!input.collision(first, result.options[first], second, result.options[second]));
    }
}
inline void
optimum(const departure_graph::Graph& input, const SearchMetrics& result, double factor) {
    const auto minimum = input.optimum();
    if (!std::isfinite(minimum)) {
        require(result.status == CbsSearchStatus::exhausted);
        return;
    }
    require(result.status == CbsSearchStatus::success && result.cost >= minimum
            && result.cost <= factor * minimum);
    physical(input, result);
}
inline void pair(unsigned bits, double scale, const NavigationReservationCbsSettings& settings) {
    const auto original = graph(bits, scale, settings, false);
    const auto selected = graph(bits, scale, settings, true);
    const departure_graph::Graph input(bits, scale);
    optimum(input, original, settings.maximumObjectiveFactor);
    optimum(input, selected, settings.maximumObjectiveFactor);
    if (settings.maximumObjectiveFactor == 1.)
        require(original == selected);
}
inline void graphs() {
    const std::array<NavigationReservationCbsSettings, 4> cases{
        NavigationReservationCbsSettings{},
        NavigationReservationCbsSettings{}
            .search(NavigationReservationCbsSearchAlgorithm::boundedArrival)
            .factor(1.),
        NavigationReservationCbsSettings{}
            .search(NavigationReservationCbsSearchAlgorithm::boundedArrival)
            .factor(1.25),
        NavigationReservationCbsSettings{}
            .search(NavigationReservationCbsSearchAlgorithm::boundedArrival)
            .factor(2.)};
    for (double scale : {.125, 1., 8.})
        for (unsigned bits = 0; bits < 64; ++bits)
            for (const auto& settings : cases)
                pair(bits, scale, settings);
}
} // namespace cbs_test::conflict_rank
