#pragma once
#include <rgn/motion/control/cbs/relative_conflicts/slot_selection_contract.h>

#include <concepts>
#include <optional>
#include <type_traits>
namespace rgn::coordination_detail {
// Private representation only. Encode/decode preserve every logical word;
// decode consumes only an encoded key or value-initialized empty key. An
// unsupported key remains an ordinary physical miss, never truncation/noPath.
// Stateless noexcept layouts own no query, allocation, callback or budget.
template <class Layout>
concept CbsRelativeConflictKeyLayout =
    std::is_empty_v<Layout> && std::default_initializable<Layout>
    && requires(
        const Layout& layout, CbsRelativeConflictKey key, typename Layout::StoredKey stored) {
           { layout.supports(key) } noexcept -> std::same_as<bool>;
           {
               layout.encode(key)
           } noexcept -> std::same_as<std::optional<typename Layout::StoredKey>>;
           { layout.decode(stored) } noexcept -> std::same_as<CbsRelativeConflictKey>;
       };
} // namespace rgn::coordination_detail
