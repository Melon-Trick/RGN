#pragma once
#include <rgn/motion/control/cbs/pair_slot_encoding.h>
#include <rgn/planning/core/query_failure.h>

#include <algorithm>
#include <cassert>
#include <memory_resource>
#include <vector>
namespace rgn::coordination_detail {
// One immutable-capacity PMR pool and one charged physical read per probe. Copies escape,
// never entry references. Aggregate slots retain their first scalar certificate and its own
// completeness. Nested writes may evict entries; only completed calculations publish replacements.
class CbsPairEstimateSlots {
    struct Entry {
        CbsPairEstimateKey key{};
        std::optional<double> cost;
        CbsPairEstimateKind kind{CbsPairEstimateKind::empty};
        bool exact{true};
    };
    std::pmr::vector<Entry> entries_;
    static bool aggregate(const Entry& e) {
        return e.kind != CbsPairEstimateKind::empty && e.kind != CbsPairEstimateKind::route;
    }
    static std::optional<CbsPairEstimate> scalar(const Entry& e, const CbsPairEstimateKey& key) {
        if (e.kind == CbsPairEstimateKind::route && e.key == key)
            return CbsPairEstimate{e.cost, e.exact};
        if (aggregate(e) && CbsPairSlotEncoding::firstScalar(e.key) == key) {
            const bool complete = e.kind != CbsPairEstimateKind::maskPartial
                                  && e.kind != CbsPairEstimateKind::maskNoPathPartial;
            if (e.kind == CbsPairEstimateKind::maskNoPath
                || e.kind == CbsPairEstimateKind::maskNoPathPartial)
                return CbsPairEstimate{std::nullopt, complete};
            return CbsPairEstimate{std::bit_cast<double>(e.key[5]), complete};
        }
        return std::nullopt;
    }
    template <class Expand>
    const Entry& read(std::size_t hash, std::size_t maximum, const Expand& expand) {
        expand();
        if (!maximum)
            throw query_detail::QueryFailure(PathStatus::budgetExceeded);
        if (entries_.empty())
            entries_.resize(std::min<std::size_t>(4096, maximum));
        return entries_[hash % entries_.size()];
    }

public:
    explicit CbsPairEstimateSlots(std::pmr::memory_resource* memory) : entries_(memory) {}
    ~CbsPairEstimateSlots() = default;
    CbsPairEstimateSlots(const CbsPairEstimateSlots&) = delete;
    CbsPairEstimateSlots& operator=(const CbsPairEstimateSlots&) = delete;
    CbsPairEstimateSlots(CbsPairEstimateSlots&&) = delete;
    CbsPairEstimateSlots& operator=(CbsPairEstimateSlots&&) = delete;
    template <class Expand>
    std::optional<CbsPairEstimate> lookup(const CbsPairEstimateKey& key,
                                          CbsPairEstimateKind kind,
                                          std::size_t hash,
                                          std::size_t maximum,
                                          const Expand& expand) {
        const auto& entry = read(hash, maximum, expand);
        if (kind == CbsPairEstimateKind::route)
            return scalar(entry, key);
        if (aggregate(entry) && CbsPairSlotEncoding::equal(entry.key, key))
            return CbsPairEstimate{entry.cost, entry.exact};
        return std::nullopt;
    }
    template <class Expand>
    CbsPairMinimumProbe probe(const CbsPairEstimateKey& minimum,
                              const CbsPairEstimateKey& first,
                              std::size_t hash,
                              std::size_t maximum,
                              const Expand& expand) {
        const auto& entry = read(hash, maximum, expand);
        CbsPairMinimumProbe result;
        if (aggregate(entry) && CbsPairSlotEncoding::equal(entry.key, minimum))
            result.minimum = CbsPairEstimate{entry.cost, entry.exact};
        result.scalar = scalar(entry, first);
        return result;
    }
    void remember(const CbsPairEstimateKey& key,
                  CbsPairEstimateKind kind,
                  std::size_t hash,
                  CbsPairEstimate value) {
        assert(kind == CbsPairEstimateKind::route && !entries_.empty());
        entries_[hash % entries_.size()] = {key, value.cost, kind, value.exact};
    }
    void rememberMinimum(const CbsPairEstimateKey& key,
                         std::size_t hash,
                         CbsPairEstimate value,
                         CbsPairEstimate first) {
        assert(!entries_.empty());
        auto compact = CbsPairSlotEncoding::compact(key);
        if (first.cost)
            compact[5] = std::bit_cast<std::uint64_t>(*first.cost);
        const auto kind = first.cost ? (first.exact ? CbsPairEstimateKind::mask
                                                    : CbsPairEstimateKind::maskPartial)
                                     : (first.exact ? CbsPairEstimateKind::maskNoPath
                                                    : CbsPairEstimateKind::maskNoPathPartial);
        entries_[hash % entries_.size()] = {compact, value.cost, kind, value.exact};
    }
};
static_assert(CbsPairEstimateStorage<CbsPairEstimateSlots>);
} // namespace rgn::coordination_detail
