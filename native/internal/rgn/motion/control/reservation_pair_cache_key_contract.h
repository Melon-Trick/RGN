#pragma once
#include <rgn/motion/control/reservation_pair_estimate_contract.h>

#include <concepts>
#include <optional>
#include <type_traits>
namespace rgn::coordination_detail {
// Query-local identity representation ONLY. Six public unsigned words remain
// exact, including all route masks, ticks and compacted first-scalar IEEE bits.
// Unsupported identity is absent, never a truncated/colliding key or noPath.
// Stateless, default-constructible, noexcept policies: no cache, allocation,
// callback, geometry, numeric rounding or retained query.
// The owner pays admission before checking capacity; composition uses the
// admitted dense actor-index range, never opaque host actor identifiers.
template <class Layout>
concept CbsPairCacheKeyLayout =
    std::is_empty_v<Layout> && std::default_initializable<Layout>
    && requires(const Layout& layout, CbsPairEstimateKey key, typename Layout::StoredKey stored) {
           { layout.supports(key) } noexcept -> std::same_as<bool>;
           {
               layout.encode(key)
           } noexcept -> std::same_as<std::optional<typename Layout::StoredKey>>;
           { layout.decode(stored) } noexcept -> std::same_as<CbsPairEstimateKey>;
       };
} // namespace rgn::coordination_detail
