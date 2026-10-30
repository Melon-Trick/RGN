#pragma once
#include <rgn/motion/control/cbs/relative_conflicts/key_layout_contract.h>

#include <array>
#include <cstdint>
#include <limits>
namespace rgn::coordination_detail {
struct CbsPackedActor16Route6RelativeConflictKey {
    using StoredKey = std::array<std::uint64_t, 2>;
    static constexpr std::uint64_t maximumActor = std::numeric_limits<std::uint16_t>::max();
    static constexpr std::uint64_t maximumRoute = 63;
    constexpr bool supports(CbsRelativeConflictKey key) const noexcept {
        return key[0] <= maximumActor && key[1] <= maximumActor && key[2] <= maximumRoute
               && key[3] <= maximumRoute;
    }
    constexpr std::optional<StoredKey> encode(CbsRelativeConflictKey key) const noexcept {
        if (!supports(key))
            return std::nullopt;
        return StoredKey{std::uint64_t{key[0]} | (std::uint64_t{key[1]} << 16U)
                             | (std::uint64_t{key[2]} << 32U) | (std::uint64_t{key[3]} << 38U),
                         std::uint64_t{key[4]}};
    }
    constexpr CbsRelativeConflictKey decode(StoredKey key) const noexcept {
        return {static_cast<std::size_t>(key[0] & maximumActor),
                static_cast<std::size_t>((key[0] >> 16U) & maximumActor),
                static_cast<std::size_t>((key[0] >> 32U) & maximumRoute),
                static_cast<std::size_t>((key[0] >> 38U) & maximumRoute),
                static_cast<std::size_t>(key[1])};
    }
};
static_assert(CbsRelativeConflictKeyLayout<CbsPackedActor16Route6RelativeConflictKey>);
} // namespace rgn::coordination_detail
