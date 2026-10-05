#pragma once
#include <rgn/motion/control/reservation_pair_cache_key_contract.h>
namespace rgn::coordination_detail {
struct CbsFullWidthPairCacheKey {
    using StoredKey = CbsPairEstimateKey;
    constexpr bool supports(CbsPairEstimateKey) const noexcept {
        return true;
    }
    constexpr std::optional<StoredKey> encode(CbsPairEstimateKey key) const noexcept {
        return key;
    }
    constexpr CbsPairEstimateKey decode(StoredKey key) const noexcept {
        return key;
    }
};
static_assert(CbsPairCacheKeyLayout<CbsFullWidthPairCacheKey>);
} // namespace rgn::coordination_detail
