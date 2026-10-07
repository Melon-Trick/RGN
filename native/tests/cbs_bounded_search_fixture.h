#pragma once
#include <rgn/motion/control/cbs/first_conflict.h>
#include <rgn/motion/control/cbs/search/algorithms.h>
#include <rgn/motion/control/cbs/search/bounded_factory.h>
#include <rgn/motion/control/navigation_reservation_cbs_search.h>
#include <rgn/motion/control/navigation_reservation_cbs_settings.h>
#include <rgn/motion/control/reservation_cbs_search.h>
#include <rgn/planning/core/query_failure.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <memory_resource>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include "cbs_conflict_selection_fixture.h"
#include "cbs_departure_graph_fixture.h"
namespace cbs_test::bounded_search {
using namespace rgn;
using namespace rgn::coordination_detail;
struct TwoGoals {
    using State = std::pmr::vector<unsigned char>;
    template <class Context>
    void initialize(Context&, CbsSearchNode<State>& node) const {
        node.constraints.push_back(0);
    }
    template <class Context>
    std::optional<double> prepare(Context&, const CbsSearchNode<State>& node) const {
        return node.options.front().route == 0 ? 10. : node.cost;
    }
    template <class Context>
    CbsBranches<CbsSearchNode<State>>
    split(Context& context, const CbsSearchNode<State>& parent, std::size_t, std::size_t) const {
        CbsBranches<CbsSearchNode<State>> result;
        for (std::size_t route : {std::size_t{1}, std::size_t{2}}) {
            auto child = context.clone(parent);
            child->options.front().route = route;
            child->constraints.front() = static_cast<unsigned char>(route);
            context.assignCost(*child);
            result.add(std::move(child));
        }
        return result;
    }
};
inline double objective(const NavigationReservationCbsSettings& settings) {
    std::size_t admitted{}, work{};
    CbsSearchContext context{
        std::size_t{2},
        std::size_t{16},
        admitted,
        std::pmr::get_default_resource(),
        [](std::size_t,
           std::optional<CbsOption>,
           std::span<const CbsFixedOccupancy>,
           std::optional<CbsOption>) { return std::optional<CbsOption>{{0, 0}}; },
        [](std::size_t, CbsOption first, std::size_t, CbsOption) { return first.route == 0; },
        [](std::size_t actor, CbsOption option) {
            return actor ? 0. : option.route == 0 ? 0. : option.route == 1 ? 11. : 10.;
        },
        [&] { ++work; },
        [](std::span<const CbsOption>) {}};
    TwoGoals domain;
    const auto result =
        searchConfiguredReservationCbs(context, domain, FirstReservationConflict{}, settings);
    if (result.status != CbsSearchStatus::success || admitted != 3 || work != 2)
        throw std::runtime_error("configured family changed partition/admission/work");
    return result.cost;
}
inline void families() {
    if (objective(NavigationReservationCbsSettings{}) != 10.
        || objective(NavigationReservationCbsSettings{}.search(
               NavigationReservationCbsSearchAlgorithm::boundedArrival))
               != 10.
        || objective(NavigationReservationCbsSettings{}
                         .search(NavigationReservationCbsSearchAlgorithm::boundedArrival)
                         .factor(1.25))
               != 11.)
        throw std::runtime_error("explicit search family lost exact default or bounded guarantee");
    if (NavigationReservationCbsSettings{}.factor(1.25).valid()
        || NavigationReservationCbsSettings{}
               .search(static_cast<NavigationReservationCbsSearchAlgorithm>(99))
               .valid())
        throw std::runtime_error("unknown family or misleading exact factor accepted");
}
inline void verify() {
    families();
    for (double factor : {1., std::nextafter(1., 2.), 1.01, 1.25, 1.5, 2.})
        for (double scale : {.125, 1., 8.})
            for (unsigned graph = 0; graph < 64; ++graph)
                static_cast<void>(departure_graph::run(
                    CbsBoundedArrivalOpenFactory(factor), graph, LastConflict{}, scale, factor));
    std::cout << "bounded_graph_searches=2304 independent_combinations=294912 scales=3 factors=6 "
                 "selectors=2 exact_default=passed\n";
}
} // namespace cbs_test::bounded_search
