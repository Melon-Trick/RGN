#pragma once
#include <rgn/motion/control/reservation_pair_cache_key_contract.h>

#include <array>
#include <cstdint>
#include <limits>
namespace rgn::coordination_detail {
struct CbsPackedActor32PairCacheKey {
    using StoredKey = std::array<std::uint64_t, 5>;
    constexpr bool supports(CbsPairEstimateKey key) const noexcept {
        constexpr auto largest = std::numeric_limits<std::uint32_t>::max();
        return key[0] <= largest && key[1] <= largest;
    }
    constexpr std::optional<StoredKey> encode(CbsPairEstimateKey key) const noexcept {
        if (!supports(key))
            return std::nullopt;
        return StoredKey{key[0] | (key[1] << 32U), key[2], key[3], key[4], key[5]};
    }
    constexpr CbsPairEstimateKey decode(StoredKey key) const noexcept {
        return {key[0] & std::numeric_limits<std::uint32_t>::max(),
                key[0] >> 32U,
                key[1],
                key[2],
                key[3],
                key[4]};
    }
};
static_assert(CbsPairCacheKeyLayout<CbsPackedActor32PairCacheKey>);
} // namespace rgn::coordination_detail
