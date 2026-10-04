#pragma once
#include "cbs_pair_minimum_fixture.h"

namespace cbs_test::compact_pair_cache {
using namespace rgn::coordination_detail;
inline void verifyCase(std::size_t maximum, bool reverse, unsigned mode) {
    cbs_test::pair_minimum::Memory memory;
    const auto bytes = std::min(maximum, std::size_t{2048}) * CbsPairEstimateSlots::entryBytes;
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
        CbsPairEstimateSlots storage(&memory);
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
inline void verify() {
    std::size_t cases{};
    for (std::size_t maximum : {0U, 1U, 7U, 2048U, 4096U, 65536U})
        for (bool reverse : {false, true})
            for (unsigned mode = 0; mode < 5; ++mode) {
                verifyCase(maximum, reverse, mode);
                ++cases;
            }
    if (cases != 60)
        throw std::logic_error("compact cache memory matrix incomplete");
}
} // namespace cbs_test::compact_pair_cache
