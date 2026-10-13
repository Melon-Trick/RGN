#pragma once
#include <rgn/motion/control/cbs/pair_matching/physical_pair_work.h>
#include <rgn/motion/control/reservation/departure/options.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>

namespace rgn::coordination_detail {
// Implements CbsPairWorkEligibility for one prepare operation and its captured
// physical context. Record only completed clear answers; reuse them after the
// first matching pass succeeds without normalization. Route and departure must
// both match the captured options. Constraints do not change physical forecasts.
// Positive answers, misses and unsupported extents still use the paid oracle.
// The traversal admits work/control before every use, including a cached decline.
// No feasibility certificate, callback, context or node is retained. Storage is
// bounded by one machine-word adjacency row per actor, with no heap allocation;
// larger groups transparently keep the physical policy. This extent is a storage
// capability, never an actor limit, behavior setting or quota credit.
class CbsSnapshotPhysicalPairWork {
    using Word = std::uint64_t;
    static constexpr std::size_t extent = std::numeric_limits<Word>::digits;
    std::array<motion_detail::ReservationDepartureOption, extent> options_{};
    mutable std::array<Word, extent> clear_{};
    std::size_t size_{};
    bool reuse_{};

public:
    explicit CbsSnapshotPhysicalPairWork(
        std::span<const motion_detail::ReservationDepartureOption> options) noexcept
        : size_(options.size() <= extent ? options.size() : 0) {
        if (size_)
            std::copy(options.begin(), options.end(), options_.begin());
    }
    void reuseClearPairs() noexcept {
        reuse_ = true;
    }
    template <class Context, class Node>
    bool operator()(Context& context, const Node& node, std::size_t a, std::size_t b) const {
        const bool identical = a < size_ && b < size_ && node.options[a] == options_[a]
                               && node.options[b] == options_[b];
        if (identical && reuse_ && (clear_[a] & (Word{1} << b)))
            return false;
        const bool conflicted = CbsPhysicalPairWorkEligibility{}(context, node, a, b);
        if (identical && !conflicted)
            clear_[a] |= Word{1} << b;
        return conflicted;
    }
};
} // namespace rgn::coordination_detail
