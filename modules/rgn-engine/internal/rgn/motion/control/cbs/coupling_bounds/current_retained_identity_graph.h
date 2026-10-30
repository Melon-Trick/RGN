#pragma once
#include <rgn/framework/graph/triangle_free_cycle.h>
#include <rgn/framework/memory/unsigned_word_pair.h>
#include <rgn/motion/control/cbs/coupling_bounds/cached_history_source_contract.h>
#include <rgn/motion/control/cbs/coupling_bounds/triangle_hint_contract.h>

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <optional>
namespace rgn::coordination_detail {
// Stack-owned immutable current subset of admitted shared adjacency words.
// Complete-positive identities are rechecked on the current query. Stale/absent
// words decline/omit hints, never costs or feasibility. No callback retained,
// allocation/charge/write. The later mathematical consumer still pays probes.
struct CbsCurrentRetainedIdentityGraph {
    std::array<std::uint64_t, 64> rows{};
    std::uint64_t operator()(std::size_t a) const noexcept {
        return rows[a];
    }
    template <CbsPairCachedHistorySource Source, CbsPairHistoryIdentityQuery Query>
    static std::optional<CbsCurrentRetainedIdentityGraph>
    collect(const Source& source, const Query& query, std::size_t count) noexcept {
        if (count > 64)
            return std::nullopt;
        const auto words = source().prefix(2 * count);
        if (!words)
            return std::nullopt;
        CbsCurrentRetainedIdentityGraph result;
        const auto mask = count == 64 ? ~std::uint64_t{0} : (std::uint64_t{1} << count) - 1;
        for (std::size_t a = 0; a < count; ++a) {
            auto bits = foundation_detail::UnsignedWordPair::read(*words, 2 * a) & mask;
            bits &= ~((std::uint64_t{1} << a) - 1);
            bits &= ~(std::uint64_t{1} << a);
            for (; bits; bits &= bits - 1) {
                const auto b = static_cast<std::size_t>(std::countr_zero(bits));
                if (!source.retained(query(a, b)))
                    continue;
                result.rows[a] |= std::uint64_t{1} << b;
                result.rows[b] |= std::uint64_t{1} << a;
            }
        }
        return result;
    }
};
static_assert(framework_detail::UndirectedWordAdjacencyView<CbsCurrentRetainedIdentityGraph>);
} // namespace rgn::coordination_detail
