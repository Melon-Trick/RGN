#pragma once
#include <rgn/motion/control/cbs/relative_conflicts/boolean_storage.h>
#include <rgn/motion/control/cbs/relative_conflicts/key_layout_selection.h>
#include <rgn/planning/core/query_failure.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <optional>
#include <stdexcept>
#include <type_traits>

#include "cbs_difference_bounds_fixture.h"
#include "cbs_relative_cache_sparse_fixture.h"
#include "cbs_relative_slot_contract_fixture.h"
namespace relative_packed_test {
using namespace rgn::coordination_detail;
using Full = CbsFullRelativeConflictKey;
using Packed = CbsPackedActor16Route6RelativeConflictKey;
using Option = rgn::motion_detail::ReservationDepartureOption;
inline void require(bool ok, const char* message) {
    if (!ok)
        throw std::runtime_error(message);
}
inline void roundTrip(CbsRelativeConflictKey key) {
    const auto encoded = Packed{}.encode(key);
    const bool supported = key[0] <= 65535 && key[1] <= 65535 && key[2] <= 63 && key[3] <= 63;
    require(Packed{}.supports(key) == supported && encoded.has_value() == supported,
            "packed support truncated actor/route");
    if (encoded)
        require(Packed{}.decode(*encoded) == key, "packed identity lost a logical word");
    require(Full{}.decode(*Full{}.encode(key)) == key, "full-width fallback lost identity");
}
inline void logicalKeys() {
    constexpr auto largest = std::numeric_limits<std::size_t>::max();
    constexpr std::array<std::size_t, 5> actors{0, 1, 65535, 65536, largest},
        routes{0, 1, 63, 64, largest}, tags{0, 1, 2, largest / 64 * 2 + 1, largest};
    std::size_t count{};
    for (auto a : actors)
        for (auto b : actors)
            for (auto first : routes)
                for (auto second : routes)
                    for (auto tag : tags) {
                        roundTrip({a, b, first, second, tag});
                        ++count;
                    }
    require(count == 3125, "layout boundary coverage changed");
}
struct LogicalEntry {
    CbsRelativeConflictKey key;
    std::uint64_t known, hits;
};
struct PackedEntry {
    Packed::StoredKey key;
    std::uint64_t known, hits;
};
template <class Layout>
std::size_t allocation(std::size_t nodes, std::size_t bytes) {
    cbs_test::difference_bounds::BoundedMemory memory(1000000);
    std::size_t allocated{};
    {
        ReservationRelativeConflictStorage<CbsDirectRelativeConflictSlot, Layout> cache(
            nodes, bytes, &memory);
        allocated = memory.liveBytes();
    }
    require(memory.liveBytes() == 0, "layout storage retained a PMR lease");
    return allocated;
}
inline void capacity() {
    for (std::size_t nodes : {0U, 1U, 2U, 7U, 2048U})
        for (std::size_t bytes : {0U, 895U, 896U, 1792U, 1000000U}) {
            const auto slots = std::min(nodes, bytes / (16 * sizeof(LogicalEntry)));
            require(allocation<Full>(nodes, bytes) == slots * sizeof(LogicalEntry),
                    "full cache capacity changed");
            require(allocation<Packed>(nodes, bytes) == slots * sizeof(PackedEntry),
                    "packed cache enlarged the admitted slot count");
        }
    require(sizeof(PackedEntry) < sizeof(LogicalEntry), "packed entry does not reduce storage");
}
template <class Layout>
void extremeRequests() {
    cbs_test::difference_bounds::BoundedMemory memory(10000);
    ReservationRelativeConflictStorage<CbsDirectRelativeConflictSlot, Layout> cache(
        7, 1000000, &memory);
    constexpr auto largest = std::numeric_limits<std::size_t>::max();
    std::size_t work{}, calls{};
    const auto oracle = [&](std::size_t, Option first, std::size_t, Option second) {
        ++work;
        ++calls;
        return first.tick != second.tick;
    };
    const auto expand = [&] { ++work; };
    for (auto tick : {std::size_t{0}, std::size_t{63}, std::size_t{64}, largest}) {
        const Option a{63, tick}, b{62, 0};
        const auto before = work;
        const bool first = cache.conflict(65535, a, 65534, b, oracle, expand);
        const bool second = cache.conflict(65534, b, 65535, a, oracle, expand);
        require(first == (tick != 0) && second == first && work - before == 2,
                "extreme departure/route identity changed");
    }
    const auto before = calls;
    for (unsigned repeat = 0; repeat < 2; ++repeat)
        require(cache.conflict(largest, {64, 64}, 0, {0, 0}, oracle, expand),
                "unsupported packed key became clear");
    require(calls - before == (std::is_same_v<Layout, Packed> ? 2U : 1U),
            "unsupported key used a truncated retained certificate");
}
inline void selection() {
    std::size_t cases{};
    for (std::size_t count : {0U, 1U, 65536U, 65537U})
        for (std::size_t routes : {0U, 1U, 64U, 65U}) {
            const bool packed = withCbsRelativeConflictKeyLayout(
                count, routes, []<class Layout>(std::type_identity<Layout>) {
                    return std::is_same_v<Layout, Packed>;
                });
            require(packed == (count <= 65536 && routes <= 64),
                    "layout dispatch failed its dense-index capability boundary");
            ++cases;
        }
    require(cases == 16, "layout dispatch coverage changed");
}
template <class Layout>
void refusal() {
    cbs_test::difference_bounds::BoundedMemory memory(10000);
    ReservationRelativeConflictStorage<CbsDirectRelativeConflictSlot, Layout> cache(
        7, 1000000, &memory);
    std::size_t calls{};
    const auto clear = [&](auto, auto, auto, auto) {
        ++calls;
        return false;
    };
    cache.conflict(65534, {63, 0}, 65535, {62, 0}, clear, [] {});
    for (auto status : {rgn::PathStatus::budgetExceeded, rgn::PathStatus::cancelled}) {
        bool refused{};
        try {
            cache.conflict(65534, {63, 0}, 65535, {62, 0}, clear, [&] {
                throw rgn::query_detail::QueryFailure(status);
            });
        } catch (const rgn::query_detail::QueryFailure& error) {
            refused = error.status == status;
        }
        require(refused && calls == 1, "packed retained payload escaped admission");
    }
    require(!cache.conflict(65535, {62, 100}, 65534, {63, 100}, clear, [] {}) && calls == 1,
            "refusal changed packed identity");
}
inline void verify() {
    relative_contract_test::verify<Packed>();
    cbs_test::relative_cache_sparse::verify<
        ReservationRelativeConflictStorage<CbsDirectRelativeConflictSlot, Packed>>();
    logicalKeys();
    capacity();
    selection();
    extremeRequests<Full>();
    extremeRequests<Packed>();
    refusal<Full>();
    refusal<Packed>();
    std::cout << "relative_packed_roundtrips=3125 pool_cases=25 dispatch=16 "
                 "extreme_departures=passed hit_refusals=4 entry_bytes="
              << sizeof(LogicalEntry) << "->" << sizeof(PackedEntry) << "\n";
}
} // namespace relative_packed_test
