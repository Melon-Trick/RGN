#pragma once
#include "cbs_pair_minimum_fixture.h"

namespace cbs_test::compact_pair_cache {
using namespace rgn::coordination_detail;
template <class Slots>
void verifyCase(std::size_t maximum, bool reverse, unsigned mode) {
    cbs_test::pair_minimum::Memory memory;
    const auto bytes = std::min(maximum, std::size_t{2048}) * Slots::entryBytes;
    if (mode == 1)
        memory.maximum = bytes ? bytes - 1 : 0;
    if (mode == 2)
        memory.fail = true;
    std::size_t work{};
    const auto expand = [&] {
        if (mode == 3)
            throw rgn::query_detail::QueryFailure(rgn::PathStatus::cancelled);
        ++work;
    };
    const CbsPairEstimateKey key{reverse ? 1U : 0U, reverse ? 0U : 1U, 63, 30, 0, 0};
    {
        Slots storage(&memory);
        bool badAlloc{}, interrupted{};
        try {
            if (storage.lookup(key, CbsPairEstimateKind::route, 0, maximum, expand))
                throw std::logic_error("cold compact cache supplied a value");
        } catch (const std::bad_alloc&) {
            badAlloc = true;
        } catch (const rgn::query_detail::QueryFailure& failure) {
            const auto expected =
                mode == 3 ? rgn::PathStatus::cancelled : rgn::PathStatus::budgetExceeded;
            if (failure.status != expected)
                throw std::logic_error("compact cache changed refusal precedence");
            interrupted = true;
        }
        const bool allocationRefused = maximum && (mode == 1 || mode == 2);
        if (badAlloc != allocationRefused || interrupted != (mode == 3 || !maximum)
            || work != (mode == 3 ? 0U : 1U))
            throw std::logic_error("compact cache changed admitted read or refusal");
        if (badAlloc || interrupted) {
            if (memory.peak || memory.live || memory.allocations)
                throw std::logic_error("refused compact cache retained storage");
        } else {
            if (memory.peak != bytes || memory.live != bytes || memory.allocations != 1)
                throw std::logic_error("private cache capacity did not meet its memory bound");
            if (mode == 4) {
                static_cast<void>(
                    storage.lookup(key, CbsPairEstimateKind::route, 0, maximum + 1, expand));
                if (memory.peak != bytes || memory.allocations != 1 || work != 2)
                    throw std::logic_error("existing cache resized or crossed a paid read");
            }
        }
    }
    if (memory.live)
        throw std::logic_error("compact cache leaked its PMR allocation");
}
template <class Action>
void refused(const Action& action, rgn::PathStatus expected) {
    try {
        action();
    } catch (const rgn::query_detail::QueryFailure& error) {
        if (error.status == expected)
            return;
        throw std::logic_error("cache retry changed refusal status");
    }
    throw std::logic_error("retained cache value bypassed admission");
}
template <class Slots>
void recovery(std::size_t maximum) {
    cbs_test::pair_minimum::Memory memory;
    std::size_t work{};
    bool cancelled{};
    const auto expand = [&] {
        ++work;
        if (cancelled)
            throw rgn::query_detail::QueryFailure(rgn::PathStatus::cancelled);
    };
    const CbsPairEstimateKey key{0, 1, 63, 30, 0, 0};
    {
        Slots storage(&memory);
        const auto read = [&](std::size_t capacity) {
            return storage.lookup(key, CbsPairEstimateKind::route, 0, capacity, expand);
        };
        memory.fail = true;
        bool allocationRefused{};
        try {
            static_cast<void>(read(maximum));
        } catch (const std::bad_alloc&) {
            allocationRefused = true;
        }
        if (!allocationRefused || work != 1 || memory.live || memory.allocations)
            throw std::logic_error("cold allocation refusal retained a certificate or lease");
        memory.fail = false;
        if (read(maximum))
            throw std::logic_error("allocation retry invented a value");
        storage.remember(key, CbsPairEstimateKind::route, 0, {7., true});
        cancelled = true;
        refused([&] { static_cast<void>(read(0)); }, rgn::PathStatus::cancelled);
        cancelled = false;
        refused([&] { static_cast<void>(read(0)); }, rgn::PathStatus::budgetExceeded);
        const auto retained = read(maximum + 1);
        const auto bytes = std::min(maximum, std::size_t{2048}) * Slots::entryBytes;
        if (!retained || retained->cost != 7. || !retained->exact || work != 5
            || memory.allocations != 1 || memory.live != bytes || memory.peak != bytes)
            throw std::logic_error("warm refusal/retry changed certificate, work or capacity");
    }
    if (memory.live)
        throw std::logic_error("cache recovery leaked its PMR lease");
}
template <class Slots>
std::size_t matrix() {
    std::size_t cases{};
    for (std::size_t maximum : {0U, 1U, 7U, 2047U, 2048U, 2049U, 4096U, 65536U})
        for (bool reverse : {false, true})
            for (unsigned mode = 0; mode < 5; ++mode) {
                verifyCase<Slots>(maximum, reverse, mode);
                ++cases;
            }
    if (cases != 80)
        throw std::logic_error("compact cache memory matrix incomplete");
    for (std::size_t maximum : {1U, 7U, 2047U, 2048U, 2049U, 65536U})
        recovery<Slots>(maximum);
    return cases;
}
inline void verify() {
    const auto cases = matrix<CbsPairEstimateSlots>() + matrix<CbsPackedActorPairEstimateSlots>();
    std::cout << "pair_cache_admissions=" << cases
              << " recovery_sequences=12 layouts=2 full_entry_bytes="
              << CbsPairEstimateSlots::entryBytes
              << " packed_entry_bytes=" << CbsPackedActorPairEstimateSlots::entryBytes << '\n';
}
} // namespace cbs_test::compact_pair_cache
