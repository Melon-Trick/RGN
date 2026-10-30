#pragma once
#include <rgn/motion/control/reservation/departure/options.h>
#include <rgn/motion/control/cbs/relative_conflicts/boolean_storage.h>
#include <rgn/planning/coordination/reservation_trajectory_index.h>
#include <rgn/planning/core/query_failure.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <iostream>
#include <limits>
#include <memory_resource>
#include <optional>
#include <stdexcept>

#include "cbs_difference_bounds_fixture.h"
#include "cbs_relative_band_fixture.h"
namespace cbs_test::relative_cache_sparse {
using namespace rgn;
using namespace rgn::coordination_detail;
using World = relative_band::Shape;
using Index = ReservationTrajectoryIndex;
using Option = motion_detail::ReservationDepartureOption;
inline void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
inline Index::View
view(const std::array<Index, 2>& indices, const World& world, std::size_t agent, Option option) {
    return {&indices[agent], static_cast<double>(option.tick) * world.quantum, world.horizon, true};
}
template <class Cache = ReservationRelativeConflictStorage<>>
inline void commonRequest(Cache& cache,
                          const std::array<Index, 2>& indices,
                          const World& world,
                          relative_band::Bound delta,
                          std::size_t common,
                          std::size_t& queries) {
    const auto oracle = [&](std::size_t a, Option first, std::size_t b, Option second) {
        return Index::conflict(
            view(indices, world, a, first), view(indices, world, b, second), world.radius, [] {});
    };
    const Option first{0,
                       common + static_cast<std::size_t>(std::max<relative_band::Bound>(0, delta))};
    const Option second{
        0, common + static_cast<std::size_t>(std::max<relative_band::Bound>(0, -delta))};
    const bool expected = oracle(0, first, 1, second).has_value();
    for (bool swapped : {false, true}) {
        const bool actual = swapped ? cache.conflict(1, second, 0, first, oracle, [] {})
                                    : cache.conflict(0, first, 1, second, oracle, [] {});
        require(actual == expected,
                "a cached clear tick must not hide another segment-pair contact in its block");
        ++queries;
    }
}
template <class Cache = ReservationRelativeConflictStorage<>>
inline void requests(Cache& cache,
                     const std::array<Index, 2>& indices,
                     const World& world,
                     unsigned order,
                     std::size_t& queries) {
    for (std::size_t i = 0; i < 97; ++i) {
        const auto slot = order == 0 ? i : (order == 1 ? 96 - i : (i * 5) % 97);
        const auto delta = static_cast<relative_band::Bound>(slot) - relative_band::cap;
        for (std::size_t common : {0U, 7U})
            commonRequest(cache, indices, world, delta, common, queries);
    }
}
template <class Cache = ReservationRelativeConflictStorage<>>
inline void sample(const World& world,
                   std::size_t capacity,
                   unsigned order,
                   std::size_t& scenes,
                   std::size_t& queries) {
    difference_bounds::BoundedMemory memory(std::size_t{1024} * 1024);
    {
        const std::array indices{
            Index(world.first, &memory, [] {}, 0), Index(world.second, &memory, [] {}, 1)};
        Cache cache(capacity, std::size_t{4} * 1024 * 1024, &memory);
        requests(cache, indices, world, order, queries);
        ++scenes;
    }
    require(memory.liveBytes() == 0, "sparse cache and index PMR leases must be released");
}
template <class Cache = ReservationRelativeConflictStorage<>>
inline void capacityOrders(const World& world, std::size_t& scenes, std::size_t& queries) {
    for (std::size_t capacity : {0U, 1U, 4096U})
        for (unsigned order : {0U, 1U, 2U})
            sample<Cache>(world, capacity, order, scenes, queries);
}
template <class Cache = ReservationRelativeConflictStorage<>>
inline void catalogs(float scale, unsigned transform, std::size_t& scenes, std::size_t& queries) {
    for (double origin : {0., 64.})
        for (double quantum : {.25, .5})
            capacityOrders<Cache>(
                relative_band::shape(scale, transform, origin, quantum), scenes, queries);
}
template <class Cache = ReservationRelativeConflictStorage<>>
inline void clearBudgetAndUnknown() {
    const auto world = relative_band::shape(1, 0, 0, .5);
    const std::array indices{Index(
                                 world.first, std::pmr::get_default_resource(), [] {}, 0),
                             Index(world.second, std::pmr::get_default_resource(), [] {}, 1)};
    std::size_t paid{}, calls{}, limit = std::numeric_limits<std::size_t>::max();
    const auto expand = [&] {
        if (paid == limit)
            throw query_detail::QueryFailure(PathStatus::budgetExceeded);
        ++paid;
    };
    const auto oracle = [&](std::size_t a, Option first, std::size_t b, Option second) {
        ++calls;
        return Index::conflict(
            view(indices, world, a, first), view(indices, world, b, second), world.radius, expand);
    };
    const Option fixed{0, 0}, clearFirst{0, 8}, clearSecond{0, 9}, unsafe{0, 16};
    Cache cache(4096, std::size_t{4} * 1024 * 1024, std::pmr::get_default_resource());
    require(!cache.conflict(0, clearFirst, 1, fixed, oracle, expand),
            "first sparse clear departure");
    paid = 0;
    require(!oracle(0, clearSecond, 1, fixed), "second sparse clear departure");
    const auto rawPaid = paid;
    paid = 0;
    calls = 0;
    limit = rawPaid;
    require(!cache.conflict(0, clearSecond, 1, fixed, oracle, expand) && calls == 1
                && paid == rawPaid,
            "ordinary clear miss must retain its exact physical query budget");
    paid = 0;
    calls = 0;
    limit = std::numeric_limits<std::size_t>::max();
    require(cache.conflict(0, unsafe, 1, fixed, oracle, expand) && calls == 1,
            "unknown unsafe departure must still invoke the full continuous oracle");
}
template <class Cache = ReservationRelativeConflictStorage<>>
inline void unknownRefusal(PathStatus status) {
    const auto world = relative_band::shape(1, 0, 0, .5);
    const std::array indices{Index(
                                 world.first, std::pmr::get_default_resource(), [] {}, 0),
                             Index(world.second, std::pmr::get_default_resource(), [] {}, 1)};
    Cache cache(4096, std::size_t{4} * 1024 * 1024, std::pmr::get_default_resource());
    const Option fixed{0, 0}, clear{0, 8}, unsafe{0, 16};
    const auto oracle = [&](std::size_t a, Option first, std::size_t b, Option second) {
        return Index::conflict(
            view(indices, world, a, first), view(indices, world, b, second), world.radius, [] {});
    };
    require(!cache.conflict(0, clear, 1, fixed, oracle, [] {}), "clear observation before refusal");
    bool refused = false;
    try {
        cache.conflict(
            0,
            unsafe,
            1,
            fixed,
            [&](auto, auto, auto, auto) -> std::optional<double> {
                throw query_detail::QueryFailure(status);
            },
            [] {});
    } catch (const query_detail::QueryFailure& e) {
        require(e.status == status, "unknown departure refusal status preserved");
        refused = true;
    }
    require(refused, "unknown departure must not turn a control failure into clearance");
    std::size_t calls{};
    const auto forbidden = [&](auto, auto, auto, auto) -> std::optional<double> {
        ++calls;
        throw std::logic_error("earlier clear entry was lost");
    };
    require(!cache.conflict(0, clear, 1, fixed, forbidden, [] {}) && calls == 0,
            "previous physical clear survives unrelated failed query");
    require(cache.conflict(0, unsafe, 1, fixed, oracle, [] {}),
            "retry of unknown departure observes real contact");
}
template <class Cache = ReservationRelativeConflictStorage<>>
inline void verify() {
    std::size_t scenes{}, queries{};
    for (float scale : {.001f, 1.f, 10000.f})
        for (unsigned transform : {0U, 1U, 2U})
            catalogs<Cache>(scale, transform, scenes, queries);
    clearBudgetAndUnknown<Cache>();
    unknownRefusal<Cache>(PathStatus::budgetExceeded);
    unknownRefusal<Cache>(PathStatus::cancelled);
    require(scenes == 324 && queries == 125712, "sparse cache campaign complete");
    std::cout << "sparse_cache_scenes=" << scenes << " requests=" << queries
              << " budget_and_unknown_guards=3\n";
}
} // namespace cbs_test::relative_cache_sparse
