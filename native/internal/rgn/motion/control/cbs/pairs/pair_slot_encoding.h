#pragma once
#include <rgn/motion/control/cbs/pairs/pair_query_identity.h>

#include <bit>
#include <cassert>
namespace rgn::coordination_detail {
// An aggregate is admitted only with at least one ambiguous mask. Ambiguous sides have
// tick zero, so five words retain its full identity; the sixth stores the first scalar
// cost bits. A kind discriminator retains scalar noPath without a numeric sentinel.
// Both 64-bit masks and the singleton side's full tick are preserved, never truncated.
struct CbsPairSlotEncoding {
    static bool admitted(const CbsPairEstimateKey& key) noexcept {
        const bool a = std::has_single_bit(key[2]), b = std::has_single_bit(key[3]);
        return key[2] && key[3] && !(a && b) && (a || key[4] == 0) && (b || key[5] == 0);
    }
    static CbsPairEstimateKey compact(const CbsPairEstimateKey& key) {
        const bool a = std::has_single_bit(key[2]), b = std::has_single_bit(key[3]);
        assert(admitted(key));
        return {key[0], key[1], key[2], key[3], a ? key[4] : (b ? key[5] : 0), 0};
    }
    static bool equal(const CbsPairEstimateKey& stored, const CbsPairEstimateKey& query) {
        const auto key = compact(query);
        for (std::size_t i = 0; i < 5; ++i)
            if (stored[i] != key[i])
                return false;
        return true;
    }
    static CbsPairEstimateKey firstScalar(const CbsPairEstimateKey& stored) {
        return {stored[0],
                stored[1],
                static_cast<std::uint64_t>(std::countr_zero(stored[2])),
                static_cast<std::uint64_t>(std::countr_zero(stored[3])),
                std::has_single_bit(stored[2]) ? stored[4] : 0,
                std::has_single_bit(stored[3]) ? stored[4] : 0};
    }
};
} // namespace rgn::coordination_detail
