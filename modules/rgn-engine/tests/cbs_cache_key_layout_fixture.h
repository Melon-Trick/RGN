#pragma once
#include <rgn/motion/control/cbs/pairs/pair_cache_storage.h>
#include <rgn/planning/core/query_failure.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <iostream>
#include <limits>
#include <memory_resource>
#include <new>
#include <stdexcept>
#include <type_traits>

#include "cbs_difference_bounds_fixture.h"
#include "cbs_first_scalar_pair_slot_reference.h"
#include "cbs_full_mask_probe_fixture.h"
#include "cbs_pair_slot_fixture.h"
namespace cbs_test::cache_key_layout {
using namespace rgn::coordination_detail;
inline void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
inline std::size_t values() {
    constexpr auto largest = std::uint64_t{std::numeric_limits<std::uint32_t>::max()};
    constexpr std::array<std::uint64_t, 8> actors{0,
                                                  1,
                                                  127,
                                                  65536,
                                                  (std::uint64_t{1} << 31) - 1,
                                                  std::uint64_t{1} << 31,
                                                  largest - 1,
                                                  largest};
    constexpr std::array<std::uint64_t, 8> words{0,
                                                 1,
                                                 63,
                                                 127,
                                                 std::uint64_t{1} << 31,
                                                 std::uint64_t{1} << 63,
                                                 0x7ff8000000000042,
                                                 std::numeric_limits<std::uint64_t>::max()};
    std::size_t checks{};
    const CbsFullWidthPairCacheKey full;
    const CbsPackedActor32PairCacheKey packed;
    for (auto a : actors)
        for (auto b : actors)
            for (auto c : words)
                for (auto d : words) {
                    const CbsPairEstimateKey key{a, b, c, d, ~c, ~d};
                    const auto x = full.encode(key);
                    const auto y = packed.encode(key);
                    require(x && y && full.decode(*x) == key && packed.decode(*y) == key,
                            "valid identity changed");
                    ++checks;
                }
    for (auto a : {largest + 1, std::uint64_t{1} << 63, std::numeric_limits<std::uint64_t>::max()})
        for (auto b : actors) {
            for (const auto key :
                 std::array<CbsPairEstimateKey, 2>{{{a, b, 0, 1, 2, 3}, {b, a, 3, 2, 1, 0}}}) {
                const auto wide = full.encode(key);
                require(wide && full.decode(*wide) == key && !packed.supports(key)
                            && !packed.encode(key),
                        "unsupported identity truncated");
                ++checks;
            }
        }
    return checks;
}
struct Admission {
    std::size_t* work;
    std::size_t limit;
    rgn::PathStatus refusal;
    void operator()() const {
        if (++*work > limit)
            throw rgn::query_detail::QueryFailure(refusal);
    }
};
template <class Slots>
inline std::size_t memory() {
    std::size_t checks{};
    for (std::size_t maximum : {1U, 7U, 16U, 4096U}) {
        const auto required = std::min(std::size_t{2048}, maximum) * Slots::entryBytes;
        for (auto bytes : std::array<std::size_t, 4>{0, required - 1, required, required + 8}) {
            cbs_test::difference_bounds::BoundedMemory resource(bytes);
            std::size_t work{};
            {
                Slots slots(&resource);
                bool refused = false;
                try {
                    static_cast<void>(
                        slots.lookup({0, 1, 0, 1, 0, 0},
                                     CbsPairEstimateKind::route,
                                     0,
                                     maximum,
                                     Admission{&work, 10, rgn::PathStatus::budgetExceeded}));
                } catch (const std::bad_alloc&) {
                    refused = true;
                }
                require(refused == (bytes < required) && work == 1
                            && resource.peak == (refused ? 0 : required),
                        "PMR floor or paid read changed");
            }
            require(resource.liveBytes() == 0, "PMR retained on return");
            ++checks;
        }
    }
    return checks;
}
template <class Read>
inline void
refusedRead(std::size_t maximum, std::size_t limit, rgn::PathStatus refusal, const Read& read) {
    difference_bounds::BoundedMemory memory(0);
    std::size_t work{};
    CbsPackedActorPairEstimateSlots slots(&memory);
    auto status = rgn::PathStatus::success;
    try {
        read(slots, maximum, Admission{&work, limit, refusal});
    } catch (const rgn::query_detail::QueryFailure& error) {
        status = error.status;
    }
    const auto expected = limit == 0     ? refusal
                          : maximum == 0 ? rgn::PathStatus::budgetExceeded
                                         : rgn::PathStatus::invalidRequest;
    require(status == expected && work == 1 && memory.peak == 0,
            "unsupported probe changed admission order or allocated");
}
inline std::size_t invalid() {
    std::size_t checks{};
    const CbsPairEstimateKey key{std::uint64_t{1} << 32, 1, 0, 1, 0, 0};
    for (std::size_t maximum : {0U, 1U, 2048U})
        for (std::size_t limit : {0U, 1U})
            for (auto refusal : {rgn::PathStatus::budgetExceeded, rgn::PathStatus::cancelled}) {
                refusedRead(maximum, limit, refusal, [&](auto& slots, auto cap, auto admission) {
                    static_cast<void>(
                        slots.lookup(key, CbsPairEstimateKind::route, 0, cap, admission));
                });
                ++checks;
            }
    return checks;
}
inline void unsupportedProbeSides(std::size_t maximum, std::size_t limit, rgn::PathStatus refusal) {
    const CbsPairEstimateKey valid{0, 1, 0, 1, 0, 0};
    const CbsPairEstimateKey invalidKey{std::uint64_t{1} << 32, 1, 0, 1, 0, 0};
    for (unsigned side : {0U, 1U, 2U}) {
        const auto minimum = side == 1 ? valid : invalidKey;
        const auto first = side == 0 ? valid : invalidKey;
        refusedRead(maximum, limit, refusal, [&](auto& slots, auto cap, auto admission) {
            static_cast<void>(slots.probe(minimum, first, 0, cap, admission));
        });
    }
}
inline std::size_t invalidProbes() {
    std::size_t checks{};
    for (std::size_t maximum : {0U, 1U, 2048U})
        for (std::size_t limit : {0U, 1U})
            for (auto refusal : {rgn::PathStatus::budgetExceeded, rgn::PathStatus::cancelled}) {
                unsupportedProbeSides(maximum, limit, refusal);
                checks += 3;
            }
    return checks;
}
template <class Write>
inline void refusedWrite(const Write& write) {
    CbsPackedActorPairEstimateSlots slots(std::pmr::new_delete_resource());
    const CbsPairEstimateKey valid{0, 1, 0, 1, 0, 0};
    const CbsPairEstimateKey invalidKey{std::uint64_t{1} << 32, 1, 0, 1, 0, 0};
    std::size_t work{};
    const auto admission = [&] { ++work; };
    static_cast<void>(slots.lookup(valid, CbsPairEstimateKind::route, 0, 1, admission));
    slots.remember(valid, CbsPairEstimateKind::route, 0, {9., true});
    auto status = rgn::PathStatus::success;
    try {
        write(slots, invalidKey);
    } catch (const rgn::query_detail::QueryFailure& error) {
        status = error.status;
    }
    const auto preserved = slots.lookup(valid, CbsPairEstimateKind::route, 0, 1, admission);
    require(status == rgn::PathStatus::invalidRequest && preserved && preserved->cost == 9.
                && preserved->exact && work == 2,
            "failed write published a truncated identity or consumed a read");
}
inline void invalidWrites() {
    refusedWrite([](auto& slots, auto key) {
        slots.remember(key, CbsPairEstimateKind::route, 0, {3., true});
    });
    refusedWrite([](auto& slots, auto key) {
        key[2] = 3;
        key[3] = 1;
        slots.rememberMinimum(key, 0, {3., true}, {1., false});
    });
}
inline std::size_t composition() {
    const auto select = []<class Slots>(std::type_identity<Slots>) { return Slots::entryBytes; };
    constexpr auto capacity = std::uint64_t{std::numeric_limits<std::uint32_t>::max()} + 1;
    for (std::uint64_t count :
         std::array<std::uint64_t, 7>{0,
                                      1,
                                      24,
                                      capacity - 1,
                                      capacity,
                                      capacity + 1,
                                      std::numeric_limits<std::uint64_t>::max()}) {
        require(withCbsPairCacheStorage(static_cast<std::size_t>(count), select)
                    == (count <= capacity ? CbsPackedActorPairEstimateSlots::entryBytes
                                          : CbsPairEstimateSlots::entryBytes),
                "composition lost full-width fallback");
    }
    require(CbsPairEstimateSlots::entryBytes == 64
                && CbsPackedActorPairEstimateSlots::entryBytes == 56,
            "entry density changed unexpectedly");
    return 7;
}
} // namespace cbs_test::cache_key_layout

namespace cbs_test::cache_key_layout {
inline void verify() {
    std::cout << "key_values=" << values() << " memory_floors="
              << memory<CbsPairEstimateSlots>() + memory<CbsPackedActorPairEstimateSlots>()
              << " unsupported_prefixes=" << invalid() + invalidProbes()
              << " compositions=" << composition() << '\n';
    invalidWrites();
    pair_slot::verify<CbsPackedActorPairEstimateSlots, std::numeric_limits<std::uint32_t>::max()>();
    full_mask_probe::verifyPolicy<pair_slot_reference::FirstScalarPairSlot,
                                  CbsPackedActorPairEstimateSlots>();
    full_mask_probe::verifyPolicy<CbsFullMaskPairSlot, CbsPackedActorPairEstimateSlots>();
    full_mask_probe::verifyPrefixReuse<CbsFullMaskPairSlot, CbsPackedActorPairEstimateSlots>();
}
} // namespace cbs_test::cache_key_layout
