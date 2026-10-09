#pragma once
#include <rgn/motion/control/cbs/coupling_bounds/triangle_hint_contract.h>

#include <limits>
namespace rgn::coordination_detail {
struct CbsPairCycleWordLayout {
    static constexpr std::size_t actors = std::numeric_limits<std::uint64_t>::digits;
    static constexpr std::size_t graphWords = 2 * actors;
};
// Stateless synchronous identity eligibility over a borrowed source. Admitted
// views are prefixes of that source's pinned writable words, or absent; they
// contain the shared graph and this policy's complete metadata. No new pool,
// admission, charge, host call or retained callback. Record/known only handle
// identity metadata; the common cycle engine owns adjacency and traversal.
// known selects work, never a mathematical certificate. The source owner
// remains live and serially synchronized throughout the entire use. Default
// construction is nonthrowing because the engine invokes stateless policies
// inside its noexcept metadata operations.
template <class Policy, class Source>
concept CbsPairCycleIdentityRetention =
    CbsPairHistoryWordSource<Source> && std::is_empty_v<Policy>
    && std::default_initializable<Policy> && std::is_nothrow_default_constructible_v<Policy>
    && requires(const Policy& policy,
                const Source& source,
                CbsRoutePairQuery query,
                const decltype(source())& words) {
           requires std::same_as<std::remove_cv_t<decltype(Policy::requiredWords)>, std::size_t>;
           typename std::integral_constant<std::size_t, Policy::requiredWords>;
           requires(Policy::requiredWords >= CbsPairCycleWordLayout::graphWords);
           { policy.admitted(source) } noexcept -> std::same_as<decltype(words.prefix(0))>;
           { policy.record(source, words, query) } noexcept -> std::same_as<void>;
           { policy.known(source, words, query) } noexcept -> std::same_as<bool>;
       };
} // namespace rgn::coordination_detail
