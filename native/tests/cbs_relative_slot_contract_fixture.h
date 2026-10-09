#pragma once
#include <rgn/motion/control/cbs/relative_conflicts/boolean_storage.h>
#include <rgn/motion/control/cbs/relative_conflicts/direct_slot.h>
#include <rgn/motion/control/cbs/relative_conflicts/key_layout_contract.h>
#include <rgn/motion/control/cbs/relative_conflicts/keys/full_width.h>
#include <rgn/motion/control/cbs/relative_conflicts/slot_selection_contract.h>
#include <rgn/motion/control/reservation/departure/options.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_failure.h>

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <type_traits>

#include "cbs_difference_bounds_fixture.h"
namespace relative_contract_test {
using namespace rgn::coordination_detail;
using Option = rgn::motion_detail::ReservationDepartureOption;
inline void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
struct OwnedOffset {
    OwnedOffset() = default;
    OwnedOffset(const OwnedOffset&) = delete;
    OwnedOffset& operator=(const OwnedOffset&) = delete;
    OwnedOffset(OwnedOffset&&) = default;
    OwnedOffset& operator=(OwnedOffset&&) = delete;
    ~OwnedOffset() = default;
    template <CbsRelativeConflictMetadataLookup Lookup>
    std::size_t operator()(std::size_t,
                           std::size_t,
                           const CbsRelativeConflictKey&,
                           const Lookup&) noexcept = delete;
    template <CbsRelativeConflictMetadataLookup Lookup>
    std::size_t operator()(std::size_t capacity,
                           std::size_t hash,
                           const CbsRelativeConflictKey&,
                           const Lookup& lookup) const noexcept {
        const auto index = (hash + 1) % capacity;
        const auto metadata = lookup(index);
        (void)metadata;
        return index;
    }
};
template <class Value>
concept HasPositivePayload = requires(Value value) { value.hits; };
static_assert(!HasPositivePayload<CbsRelativeConflictMetadata>);
template <class Cache>
void request(Cache& cache,
             std::size_t a,
             std::size_t route,
             std::size_t tick,
             std::size_t common,
             bool swapped,
             std::size_t& work,
             std::size_t& calls) {
    const Option first{route, common + tick}, second{3 - route, common};
    const auto oracle = [&](std::size_t from, Option x, std::size_t to, Option y) {
        ++work;
        ++calls;
        return (from + to + x.route + y.route + x.tick + y.tick) % 3 == 0;
    };
    const auto expand = [&] { ++work; };
    const bool expected = (a + a + 1 + 3 + tick) % 3 == 0;
    const bool actual = swapped ? cache.conflict(a + 1, second, a, first, oracle, expand)
                                : cache.conflict(a, first, a + 1, second, oracle, expand);
    require(actual == expected,
            "selected relative slot changed shared-shift/swapped physical result");
}
template <class Selection, CbsRelativeConflictKeyLayout Layout = CbsFullRelativeConflictKey>
void trace(std::size_t capacity, std::size_t& queries) {
    cbs_test::difference_bounds::BoundedMemory memory(1000000);
    std::size_t work{}, calls{};
    {
        ReservationRelativeConflictStorage<Selection, Layout> cache(capacity, 4000000, &memory);
        static_assert(!std::is_copy_constructible_v<decltype(cache)>);
        static_assert(!std::is_move_constructible_v<decltype(cache)>);
        for (std::size_t ordinal = 0; ordinal < std::size_t{8} * 4 * 129; ++ordinal) {
            const auto a = ordinal / (std::size_t{4} * 129), route = (ordinal / 129) % 4,
                       tick = ordinal % 129;
            request(cache, a, route, tick, 0, false, work, calls);
            request(cache, a, route, tick, 1000, false, work, calls);
            request(cache, a, route, tick, 0, true, work, calls);
            request(cache, a, route, tick, 1000, true, work, calls);
        }
        require(work == std::size_t{8} * 4 * 129 * 4 && calls > 0,
                "slot policy bypassed physical/hit admission");
        queries += work;
    }
    require(memory.liveBytes() == 0, "slot strategy or cache retained PMR lease");
}
template <class Selection, CbsRelativeConflictKeyLayout Layout = CbsFullRelativeConflictKey>
void refused(rgn::PathStatus status) {
    cbs_test::difference_bounds::BoundedMemory memory(10000);
    ReservationRelativeConflictStorage<Selection, Layout> cache(7, 1000000, &memory);
    std::size_t calls{};
    const auto clear = [&](auto, auto, auto, auto) {
        ++calls;
        return false;
    };
    cache.conflict(0, {0, 0}, 1, {0, 0}, clear, [] {});
    bool failed = false;
    try {
        cache.conflict(
            0, {0, 0}, 1, {0, 0}, clear, [&] { throw rgn::query_detail::QueryFailure(status); });
    } catch (const rgn::query_detail::QueryFailure& error) {
        failed = error.status == status;
    }
    require(failed && calls == 1, "retained clear certificate escaped execution control");
    require(!cache.conflict(1, {0, 100}, 0, {0, 100}, clear, [] {}) && calls == 1,
            "refused hit changed canonical retained identity");
}
template <CbsRelativeConflictKeyLayout Layout = CbsFullRelativeConflictKey>
void verify() {
    std::size_t queries{};
    for (std::size_t capacity : {0U, 1U, 2U, 7U, 4096U}) {
        trace<CbsDirectRelativeConflictSlot, Layout>(capacity, queries);
        trace<OwnedOffset, Layout>(capacity, queries);
    }
    for (auto status : {rgn::PathStatus::budgetExceeded, rgn::PathStatus::cancelled}) {
        refused<CbsDirectRelativeConflictSlot, Layout>(status);
        refused<OwnedOffset, Layout>(status);
    }
    require(queries == 165120, "relative slot contract coverage changed");
    std::cout << "relative_slot_contract_requests=" << queries
              << " capacities=5 owned_move_only=passed hit_refusals=4 no_payload_metadata=passed\n";
}
} // namespace relative_contract_test
