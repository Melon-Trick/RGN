#pragma once
#include <rgn/framework/memory/unsigned_word_pair.h>
#include <rgn/motion/control/cbs/pairs/pair_query_identity.h>
#include <rgn/motion/control/cbs/coupling_bounds/fixed_pair_history_extent.h>
#include <rgn/motion/control/cbs/coupling_bounds/cycle_retention_contract.h>
namespace rgn::coordination_detail {
// Complete six-word identities in the admitted tail, never truncated fields.
// The extent policy selects fixed or all available whole records; this shared
// ring kernel checks collisions and publishes identities before graph writes.
template <CbsPairHistoryExtent Extent = CbsFixedPairHistoryExtent>
struct CbsWordPairIdentityRetention {
    static constexpr std::size_t graphWords = CbsPairCycleWordLayout::graphWords;
    static constexpr std::size_t keyWords = 12, recordWords = keyWords + 1;
    static_assert(Extent::minimumRecords
                  <= (std::numeric_limits<std::size_t>::max() - graphWords) / recordWords);
    static constexpr std::size_t requiredWords = graphWords + Extent::minimumRecords * recordWords;
    template <CbsPairHistoryWordSource Source>
    auto admitted(const Source& source) const noexcept {
        const auto words = source();
        const auto count = Extent{}(words.size(), graphWords, recordWords);
        using Result = decltype(words.prefix(0));
        if (count < Extent::minimumRecords || words.size() < graphWords
            || count > (words.size() - graphWords) / recordWords)
            return Result{};
        return words.prefix(graphWords + count * recordWords);
    }
    template <class Source, foundation_detail::WordStorageWritable View>
    void record(const Source&, const View& words, CbsRoutePairQuery query) const noexcept {
        const auto identity = key(query);
        const auto start = offset(identity, words.size());
        words.write(start + keyWords, 0);
        for (std::size_t i = 0; i < identity.size(); ++i)
            foundation_detail::UnsignedWordPair::write(words, start + 2 * i, identity[i]);
        words.write(start + keyWords, 1);
    }
    template <class Source, foundation_detail::WordStorageReadable View>
    bool known(const Source&, const View& words, CbsRoutePairQuery query) const noexcept {
        const auto identity = key(query);
        const auto start = offset(identity, words.size());
        if (!words.read(start + keyWords))
            return false;
        for (std::size_t i = 0; i < identity.size(); ++i)
            if (foundation_detail::UnsignedWordPair::read(words, start + 2 * i) != identity[i])
                return false;
        return true;
    }

private:
    static CbsPairEstimateKey key(CbsRoutePairQuery q) noexcept {
        return {q.a, q.b, q.firstRoutes, q.secondRoutes, q.firstTick, q.secondTick};
    }
    static std::size_t offset(const CbsPairEstimateKey& identity, std::size_t words) noexcept {
        const auto count = (words - graphWords) / recordWords;
        return graphWords + (CbsPairQueryIdentity::slot(identity) % count) * recordWords;
    }
};
} // namespace rgn::coordination_detail
