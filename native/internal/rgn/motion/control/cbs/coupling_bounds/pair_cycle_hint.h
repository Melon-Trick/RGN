#pragma once
#include <rgn/framework/memory/unsigned_word_pair.h>
#include <rgn/motion/control/cbs/coupling_bounds/cycle_retention_contract.h>

#include <algorithm>
#include <bit>
#include <utility>
namespace rgn::coordination_detail {
// One cycle graph/traversal engine; composition supplies identity retention.
// Adjacency only selects work. Paid pair probes still establish all costs,
// positivity and normalization in the matching consumer.
template <CbsPairHistoryWordSource Source, class Retention>
    requires CbsPairCycleIdentityRetention<Retention, Source>
class CbsPairCycleHint {
    Source source_;
    static bool supported(CbsRoutePairQuery q) noexcept {
        return q.a != q.b && q.a < CbsPairCycleWordLayout::actors
               && q.b < CbsPairCycleWordLayout::actors;
    }
    auto admittedWords() const noexcept {
        const auto words = Retention{}.admitted(source_);
        if (!words || words->size() < Retention::requiredWords)
            return decltype(words){};
        return words;
    }

public:
    static constexpr std::size_t requiredWords = Retention::requiredWords;
    explicit CbsPairCycleHint(Source source) noexcept : source_(std::move(source)) {}
    void record(CbsRoutePairQuery query) noexcept {
        if (!supported(query))
            return;
        const auto words = admittedWords();
        if (!words)
            return;
        Retention{}.record(source_, *words, query);
        foundation_detail::UnsignedWordPair::write(
            *words,
            2 * query.a,
            foundation_detail::UnsignedWordPair::read(*words, 2 * query.a)
                | (std::uint64_t{1} << query.b));
        foundation_detail::UnsignedWordPair::write(
            *words,
            2 * query.b,
            foundation_detail::UnsignedWordPair::read(*words, 2 * query.b)
                | (std::uint64_t{1} << query.a));
    }
    std::uint64_t candidates(CbsRoutePairQuery query) const noexcept {
        if (!supported(query))
            return 0;
        const auto words = admittedWords();
        if (!words)
            return 0;
        return foundation_detail::UnsignedWordPair::read(*words, 2 * query.a)
               & foundation_detail::UnsignedWordPair::read(*words, 2 * query.b);
    }
    bool possible(CbsRoutePairQuery query) const noexcept {
        return candidates(query) != 0;
    }
    template <CbsPairHistoryIdentityQuery Query>
    std::uint64_t candidates(CbsRoutePairQuery pair, const Query& query) const noexcept {
        const auto words = admittedWords();
        if (!words || !supported(pair))
            return 0;
        std::uint64_t result{};
        for (auto bits = candidates(pair); bits; bits &= bits - 1) {
            const auto third = static_cast<std::size_t>(std::countr_zero(bits));
            if (Retention{}.known(
                    source_, *words, query(std::min(pair.a, third), std::max(pair.a, third)))
                && Retention{}.known(
                    source_, *words, query(std::min(pair.b, third), std::max(pair.b, third))))
                result |= std::uint64_t{1} << third;
        }
        return result;
    }
};
} // namespace rgn::coordination_detail
