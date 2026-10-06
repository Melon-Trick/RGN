#pragma once

#include <rgn/framework/memory/budget_memory_resource.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/control/cbs/retained_capacity.h>

#include <array>
#include <limits>
#include <map>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace cbs_test {
struct CapacityOccupant {
    std::vector<rgn::NavigationTimedPoint> points;
};
inline void retainedCapacityOwnership() {
    using namespace rgn;
    using namespace rgn::coordination_detail;
    static_assert(std::is_nothrow_move_constructible_v<CbsRetainedCapacity>);
    static_assert(!std::is_copy_constructible_v<CbsRetainedCapacity>);
    std::array<NavigationPreparedReservation, 2> agents;
    agents[0].execution.identity = 11;
    agents[1].execution.identity = 12;
    std::map<std::uint64_t, CapacityOccupant> reservations;
    reservations[11].points.resize(9);
    reservations[13].points.resize(2);
    reservations[17].points.resize(3);
    NavigationReservationSettings settings;
    settings.agents(4).points(10);
    RetainedMemoryBudget budget(128);
    foundation_detail::BudgetMemoryResource memory(budget);
    for (const bool reverse : {false, true}) {
        if (reverse)
            std::swap(agents[0], agents[1]);
        std::array<NavigationPreparedReservationCatalog, 2> catalogs;
        catalogs[0].routes = std::span(agents).first(1);
        catalogs[1].routes = std::span(agents).last(1);
        for (const bool catalog : {false, true}) {
            const auto view = catalog ? motion_detail::ReservationCandidateView(catalogs)
                                      : motion_detail::ReservationCandidateView(agents);
            {
                const auto captured =
                    captureCbsRetainedCapacity(view, reservations, settings, 7, &memory);
                if (captured.owners != std::pmr::vector<std::uint64_t>{11, 12} || !captured.owns(11)
                    || !captured.owns(12) || captured.owns(13) || captured.thirdPartyAgents != 2
                    || captured.thirdPartyPoints != 5 || captured.maximumPoints != 5
                    || budget.used() != 2 * sizeof(std::uint64_t))
                    throw std::runtime_error(
                        "CBS retained capture lost ownership, capacity or PMR extent");
                const auto original = agents[0].execution.identity;
                agents[0].execution.identity = 93;
                if (!captured.owns(original) || captured.owns(93))
                    throw std::runtime_error("CBS captured owners still alias catalog identities");
                agents[0].execution.identity = original;
                const auto capped =
                    captureCbsRetainedCapacity(view, reservations, settings, 3, &memory);
                if (capped.maximumPoints != 3 || reservations.at(11).points.size() != 9)
                    throw std::runtime_error(
                        "CBS retained capture changed the recovery cap or snapshot");
            }
            if (budget.used() != 0)
                throw std::runtime_error("CBS retained identity storage outlived its value");
        }
    }
}

inline void retainedCapacityRefusal() {
    using namespace rgn;
    using namespace rgn::coordination_detail;
    std::array<NavigationPreparedReservation, 2> agents;
    agents[0].execution.identity = 11;
    agents[1].execution.identity = 12;
    const motion_detail::ReservationCandidateView view(agents);
    std::map<std::uint64_t, CapacityOccupant> reservations;
    reservations[13].points.resize(2);
    reservations[17].points.resize(3);
    for (const auto& [maximumAgents, maximumPoints] :
         {std::pair{1U, 10U}, std::pair{4U, 4U}, std::pair{3U, 10U}}) {
        RetainedMemoryBudget budget(128);
        foundation_detail::BudgetMemoryResource memory(budget);
        NavigationReservationSettings settings;
        settings.agents(maximumAgents).points(maximumPoints);
        bool refused{};
        try {
            static_cast<void>(captureCbsRetainedCapacity(view, reservations, settings, 7, &memory));
        } catch (const query_detail::QueryFailure& error) {
            refused = error.status == PathStatus::budgetExceeded;
        }
        if (!refused || budget.used() != 0)
            throw std::runtime_error(
                "CBS retained capacity admitted an overfull table or leaked scratch");
    }
    NavigationReservationSettings settings;
    settings.agents(4).points(5);
    const auto full = captureCbsRetainedCapacity(
        view, reservations, settings, 7, std::pmr::get_default_resource());
    if (full.maximumPoints != 0)
        throw std::runtime_error("CBS full retained point capacity underflowed");
    settings.agents(std::numeric_limits<std::size_t>::max())
        .points(std::numeric_limits<std::size_t>::max());
    const auto wide = captureCbsRetainedCapacity(
        view, reservations, settings, 7, std::pmr::get_default_resource());
    if (wide.maximumPoints != 7)
        throw std::runtime_error("CBS retained capacity lost wide-limit subtraction semantics");
}

inline void retainedCapacityAllocationOrder() {
    using namespace rgn;
    using namespace rgn::coordination_detail;
    std::array<NavigationPreparedReservation, 2> agents;
    agents[0].execution.identity = 11;
    agents[1].execution.identity = 12;
    const motion_detail::ReservationCandidateView view(agents);
    const std::map<std::uint64_t, CapacityOccupant> reservations;
    const NavigationReservationSettings settings;
    for (const std::size_t limit : {0U, 8U, 16U, 23U, 24U}) {
        RetainedMemoryBudget budget(limit);
        foundation_detail::BudgetMemoryResource memory(budget);
        bool refused{};
        try {
            const auto captured =
                captureCbsRetainedCapacity(view, reservations, settings, 7, &memory);
            if (captured.thirdPartyAgents != 0 || captured.maximumPoints != 7
                || budget.used() != 2 * sizeof(std::uint64_t))
                throw std::runtime_error("CBS empty retained table changed admitted owner storage");
        } catch (const foundation_detail::MemoryBudgetExceeded&) {
            refused = true;
        }
        if (refused != (limit < 3 * sizeof(std::uint64_t)) || budget.used() != 0)
            throw std::runtime_error("CBS owner growth lost old/new overlap or refusal rollback");
    }
}
} // namespace cbs_test
