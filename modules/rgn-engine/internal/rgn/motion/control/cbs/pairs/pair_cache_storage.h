#pragma once
#include <rgn/motion/control/cbs/pairs/pair_estimate_slots.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>
namespace rgn::coordination_detail {
// Dense actor indices are bounded by the admitted view size. The private
// representation never changes an opaque host ID, route/mask or public tick.
// Full-width storage preserves the entire uint64 domain above packed capacity.
template <class Action>
decltype(auto) withCbsPairCacheStorage(std::size_t count, const Action& action) {
    constexpr auto capacity = std::uint64_t{std::numeric_limits<std::uint32_t>::max()} + 1;
    if (count <= capacity)
        return action(std::type_identity<CbsPackedActorPairEstimateSlots>{});
    return action(std::type_identity<CbsPairEstimateSlots>{});
}
} // namespace rgn::coordination_detail
