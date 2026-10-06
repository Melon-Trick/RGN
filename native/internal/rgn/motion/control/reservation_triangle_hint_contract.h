#pragma once
#include <rgn/framework/memory/word_storage_contract.h>
#include <rgn/motion/control/reservation_pair_estimate_contract.h>

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <utility>
namespace rgn::coordination_detail {
// Synchronous borrowed word source. It returns pinned admitted storage without
// admission, allocation, host callbacks or independent costs. Empty/short views
// decline history use. Source ownership never extends the underlying lifetime.
template <class Source>
concept CbsPairHistoryWordSource =
    std::is_nothrow_move_constructible_v<Source> && requires(const Source& source) {
        { source() } noexcept;
        requires foundation_detail::WordStorageWritable<decltype(source())>;
    };
// Current complete pair identities, not geometric/cost certificates. Queries
// are pure synchronous getters over the immutable current node snapshot.
template <class Query>
concept CbsPairHistoryIdentityQuery = requires(const Query& query, std::size_t a, std::size_t b) {
    { query(a, b) } noexcept -> std::same_as<CbsRoutePairQuery>;
};
// Optional historical work-selection metadata ONLY. A nonzero candidate merely
// allows a retained paid probe; unknown/unsupported declines extra work. Neither
// edges nor identity membership confer cost, exactness, infeasibility or coverage.
using CbsPairHistoryIdentityFunction = CbsRoutePairQuery (*)(std::size_t, std::size_t) noexcept;
template <class Hint>
concept CbsTriangleProbeHint = requires(Hint& hint,
                                        const Hint& readonly,
                                        CbsRoutePairQuery pair,
                                        CbsPairHistoryIdentityFunction query) {
    { hint.record(pair) } noexcept -> std::same_as<void>;
    { readonly.possible(pair) } noexcept -> std::same_as<bool>;
    { readonly.candidates(pair) } noexcept -> std::same_as<std::uint64_t>;
    { readonly.candidates(pair, query) } noexcept -> std::same_as<std::uint64_t>;
};
template <class Factory, class Storage>
concept CbsPairHistoryFactory = std::is_empty_v<Factory> && std::default_initializable<Factory>
                                && requires(const Factory& factory, Storage& storage) {
                                       { factory(storage) } noexcept;
                                       requires CbsTriangleProbeHint<decltype(factory(storage))>;
                                   };
} // namespace rgn::coordination_detail
