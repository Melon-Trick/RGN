#pragma once
#include <rgn/motion/control/cbs/pair_query_identity.h>
#include <rgn/motion/control/coupling_bounds/fixed_pair_history_extent.h>
#include <rgn/motion/control/reservation_triangle_hint_contract.h>

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <utility>
namespace rgn::coordination_detail {
// Shared full-identity history kernel; extent policy selects whole admitted records.
// Never actor/fixture identities. All graph/ring cells
// reside in an admitted borrowed prefix; only the source facade is retained.
// Serial query-local consumer; new cache words start zero. Certificate writes
// preserve cells. The owner outlives this source, which never resizes storage.
template <CbsPairHistoryWordSource Source, CbsPairHistoryExtent Extent = CbsFixedPairHistoryExtent>
class CbsWordPairCycleHint {
    static constexpr std::size_t actors = std::numeric_limits<std::uint64_t>::digits;
    static constexpr std::size_t graphWords = 2 * actors;
    static constexpr std::size_t keyWords = 12, recordWords = keyWords + 1;
    static_assert(Extent::minimumRecords
                  <= (std::numeric_limits<std::size_t>::max() - graphWords) / recordWords);
    Source source_;
    template <class View>
    static std::uint64_t read64(const View& view, std::size_t start) noexcept {
        return std::uint64_t{view.read(start)} | (std::uint64_t{view.read(start + 1)} << 32);
    }
    template <class View>
    static void write64(const View& view, std::size_t start, std::uint64_t value) noexcept {
        view.write(start, static_cast<std::uint32_t>(value));
        view.write(start + 1, static_cast<std::uint32_t>(value >> 32));
    }
    static CbsPairEstimateKey key(CbsRoutePairQuery q) noexcept {
        return {q.a, q.b, q.firstRoutes, q.secondRoutes, q.firstTick, q.secondTick};
    }
    static bool supported(CbsRoutePairQuery q) noexcept {
        return q.a != q.b && q.a < actors && q.b < actors;
    }
    static std::size_t offset(const CbsPairEstimateKey& identity, std::size_t words) noexcept {
        const auto count = (words - graphWords) / recordWords;
        return graphWords + (CbsPairQueryIdentity::slot(identity) % count) * recordWords;
    }
    auto admittedWords() const noexcept {
        const auto words = source_();
        const auto count = Extent{}(words.size(), graphWords, recordWords);
        using Result = decltype(words.prefix(0));
        if (count < Extent::minimumRecords || words.size() < graphWords
            || count > (words.size() - graphWords) / recordWords)
            return Result{};
        return words.prefix(graphWords + count * recordWords);
    }
    template <class View>
    static bool known(const View& words, CbsRoutePairQuery query) noexcept {
        const auto identity = key(query);
        const auto start = offset(identity, words.size());
        if (!words.read(start + keyWords))
            return false;
        for (std::size_t i = 0; i < identity.size(); ++i)
            if (read64(words, start + 2 * i) != identity[i])
                return false;
        return true;
    }

public:
    static constexpr std::size_t requiredWords = graphWords + Extent::minimumRecords * recordWords;
    explicit CbsWordPairCycleHint(Source source) noexcept : source_(std::move(source)) {}
    void record(CbsRoutePairQuery query) noexcept {
        if (!supported(query))
            return;
        const auto words = admittedWords();
        if (!words)
            return;
        const auto identity = key(query);
        const auto start = offset(identity, words->size());
        words->write(start + keyWords, 0);
        for (std::size_t i = 0; i < identity.size(); ++i)
            write64(*words, start + 2 * i, identity[i]);
        words->write(start + keyWords, 1);
        write64(*words, 2 * query.a, read64(*words, 2 * query.a) | (std::uint64_t{1} << query.b));
        write64(*words, 2 * query.b, read64(*words, 2 * query.b) | (std::uint64_t{1} << query.a));
    }
    std::uint64_t candidates(CbsRoutePairQuery query) const noexcept {
        if (!supported(query))
            return 0;
        const auto words = admittedWords();
        if (!words)
            return 0;
        return read64(*words, 2 * query.a) & read64(*words, 2 * query.b);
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
            if (known(*words, query(std::min(pair.a, third), std::max(pair.a, third)))
                && known(*words, query(std::min(pair.b, third), std::max(pair.b, third))))
                result |= std::uint64_t{1} << third;
        }
        return result;
    }
};
} // namespace rgn::coordination_detail
