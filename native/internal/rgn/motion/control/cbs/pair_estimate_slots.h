#pragma once
#include <rgn/framework/memory/member_word_view.h>
#include <rgn/motion/control/cbs/pair_cache_keys/full_width.h>
#include <rgn/motion/control/cbs/pair_cache_keys/packed_actor32.h>
#include <rgn/motion/control/cbs/pair_slot_encoding.h>
#include <rgn/motion/control/reservation_pair_metadata_contract.h>
#include <rgn/motion/control/reservation_pair_positive_observation_contract.h>
#include <rgn/motion/control/reservation_pair_retained_identity_contract.h>
#include <rgn/planning/core/query_failure.h>

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <memory_resource>
#include <span>
#include <vector>
namespace rgn::coordination_detail {
// One immutable-capacity PMR pool and one charged physical read per probe. Copies escape,
// never entry references. Aggregate slots retain their first scalar certificate and its own
// completeness. Nested writes may evict entries; only completed calculations publish replacements.
template <CbsPairCacheKeyLayout KeyLayout = CbsFullWidthPairCacheKey>
class CbsPairEstimateSlotStorage {
    struct Entry {
        typename KeyLayout::StoredKey key{};
        std::uint64_t costBits{};
        CbsPairEstimateKind kind{CbsPairEstimateKind::empty};
        bool exact{true};
        bool hasCost{};
        std::uint8_t positiveKinds{};
        std::uint32_t metadataWord{};
    };
    // Private fixed-capacity memoization, independent of public node/work limits.
    // Fewer slots may recompute values, never restore an evicted certificate.
    static constexpr std::size_t maximumRetainedEntries = 2048;
    std::pmr::vector<Entry> entries_;
    // Presence is independent of the entire IEEE payload, including signed zero.
    // No numeric sentinel is used. Copies reconstruct the unchanged value contract.
    static CbsPairEstimate value(const Entry& entry) {
        return {entry.hasCost ? std::optional<double>{std::bit_cast<double>(entry.costBits)}
                              : std::nullopt,
                entry.exact};
    }
    static Entry
    encoded(const CbsPairEstimateKey& key, CbsPairEstimateKind kind, CbsPairEstimate estimate) {
        const auto stored = KeyLayout{}.encode(key);
        if (!stored)
            throw query_detail::QueryFailure(PathStatus::invalidRequest);
        return {*stored,
                estimate.cost ? std::bit_cast<std::uint64_t>(*estimate.cost) : 0,
                kind,
                estimate.exact,
                estimate.cost.has_value()};
    }
    static void publish(Entry& destination, Entry estimate) {
        const auto metadata = destination.metadataWord;
        destination = estimate;
        destination.metadataWord = metadata;
    }
    static std::uint8_t positiveBit(CbsPairEstimateKind kind) noexcept {
        return kind == CbsPairEstimateKind::route ? 1 : kind == CbsPairEstimateKind::mask ? 2 : 0;
    }
    bool canRecordPositive(const CbsPairEstimateKey& key,
                           CbsPairEstimateKind kind,
                           std::size_t hash) const noexcept {
        if (!retainsComplete(key, kind, hash))
            return false;
        const auto& entry = entries_[hash % entries_.size()];
        if (kind == CbsPairEstimateKind::route)
            return scalar(entry, key)->cost.has_value();
        return entry.hasCost;
    }
    static bool aggregate(const Entry& e) {
        return e.kind != CbsPairEstimateKind::empty && e.kind != CbsPairEstimateKind::route;
    }
    static bool minimumIdentity(const Entry& entry, const CbsPairEstimateKey& key) {
        return aggregate(entry) && CbsPairSlotEncoding::equal(KeyLayout{}.decode(entry.key), key);
    }
    static std::optional<CbsPairEstimate> scalar(const Entry& e, const CbsPairEstimateKey& key) {
        const auto stored = KeyLayout{}.decode(e.key);
        if (e.kind == CbsPairEstimateKind::route && stored == key)
            return value(e);
        if (aggregate(e) && CbsPairSlotEncoding::firstScalar(stored) == key) {
            const bool complete = e.kind != CbsPairEstimateKind::maskPartial
                                  && e.kind != CbsPairEstimateKind::maskNoPathPartial;
            if (e.kind == CbsPairEstimateKind::maskNoPath
                || e.kind == CbsPairEstimateKind::maskNoPathPartial)
                return CbsPairEstimate{std::nullopt, complete};
            return CbsPairEstimate{std::bit_cast<double>(stored[5]), complete};
        }
        return std::nullopt;
    }
    template <class Expand>
    const Entry& read(std::size_t hash,
                      std::size_t maximum,
                      const Expand& expand,
                      const CbsPairEstimateKey& key,
                      const CbsPairEstimateKey& first) {
        expand();
        if (!maximum)
            throw query_detail::QueryFailure(PathStatus::budgetExceeded);
        if (!KeyLayout{}.supports(key) || !KeyLayout{}.supports(first))
            throw query_detail::QueryFailure(PathStatus::invalidRequest);
        if (entries_.empty())
            entries_.resize(std::min(maximumRetainedEntries, maximum));
        return entries_[hash % entries_.size()];
    }

public:
    static constexpr std::size_t entryBytes = sizeof(Entry);
    auto metadataWords() noexcept {
        return foundation_detail::MemberWordView<Entry, &Entry::metadataWord>(
            std::span<Entry>(entries_));
    }
    auto metadataWords() const noexcept {
        return foundation_detail::MemberWordView<const Entry, &Entry::metadataWord>(
            std::span<const Entry>(entries_));
    }

    explicit CbsPairEstimateSlotStorage(std::pmr::memory_resource* memory) : entries_(memory) {}
    ~CbsPairEstimateSlotStorage() = default;
    CbsPairEstimateSlotStorage(const CbsPairEstimateSlotStorage&) = delete;
    CbsPairEstimateSlotStorage& operator=(const CbsPairEstimateSlotStorage&) = delete;
    CbsPairEstimateSlotStorage(CbsPairEstimateSlotStorage&&) = delete;
    CbsPairEstimateSlotStorage& operator=(CbsPairEstimateSlotStorage&&) = delete;
    bool retainsComplete(const CbsPairEstimateKey& key,
                         CbsPairEstimateKind kind,
                         std::size_t hash) const noexcept {
        if (entries_.empty() || !KeyLayout{}.supports(key))
            return false;
        const auto& entry = entries_[hash % entries_.size()];
        if (kind == CbsPairEstimateKind::route) {
            const auto retained = scalar(entry, key);
            return retained && retained->exact;
        }
        return kind == CbsPairEstimateKind::mask && CbsPairSlotEncoding::admitted(key)
               && entry.exact && minimumIdentity(entry, key);
    }
    void recordPositive(const CbsPairEstimateKey& key,
                        CbsPairEstimateKind kind,
                        std::size_t hash) noexcept {
        if (canRecordPositive(key, kind, hash))
            entries_[hash % entries_.size()].positiveKinds |= positiveBit(kind);
    }
    bool retainsPositive(const CbsPairEstimateKey& key,
                         CbsPairEstimateKind kind,
                         std::size_t hash) const noexcept {
        return retainsComplete(key, kind, hash)
               && (entries_[hash % entries_.size()].positiveKinds & positiveBit(kind)) != 0;
    }
    template <class Expand>
    std::optional<CbsPairEstimate> lookup(const CbsPairEstimateKey& key,
                                          CbsPairEstimateKind kind,
                                          std::size_t hash,
                                          std::size_t maximum,
                                          const Expand& expand) {
        const auto& entry = read(hash, maximum, expand, key, key);
        if (kind == CbsPairEstimateKind::route)
            return scalar(entry, key);
        if (minimumIdentity(entry, key))
            return value(entry);
        return std::nullopt;
    }
    template <class Expand>
    CbsPairMinimumProbe probe(const CbsPairEstimateKey& minimum,
                              const CbsPairEstimateKey& first,
                              std::size_t hash,
                              std::size_t maximum,
                              const Expand& expand) {
        const auto& entry = read(hash, maximum, expand, minimum, first);
        CbsPairMinimumProbe result;
        if (minimumIdentity(entry, minimum))
            result.minimum = value(entry);
        result.scalar = scalar(entry, first);
        return result;
    }
    void remember(const CbsPairEstimateKey& key,
                  CbsPairEstimateKind kind,
                  std::size_t hash,
                  CbsPairEstimate value) {
        assert(kind == CbsPairEstimateKind::route && !entries_.empty());
        publish(entries_[hash % entries_.size()], encoded(key, kind, value));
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
        publish(entries_[hash % entries_.size()], encoded(compact, kind, value));
    }
};
using CbsPairEstimateSlots = CbsPairEstimateSlotStorage<CbsFullWidthPairCacheKey>;
using CbsPackedActorPairEstimateSlots = CbsPairEstimateSlotStorage<CbsPackedActor32PairCacheKey>;
static_assert(CbsPairMinimumProbeStorage<CbsPairEstimateSlots>);
static_assert(CbsPairMetadataOwner<CbsPairEstimateSlots>);
static_assert(CbsPairMetadataOwner<CbsPackedActorPairEstimateSlots>);
static_assert(CbsPairMinimumProbeStorage<CbsPackedActorPairEstimateSlots>);
static_assert(CbsPairRetainedIdentityStorage<CbsPairEstimateSlots>);
static_assert(CbsPairPositiveObservationStorage<CbsPairEstimateSlots>);
static_assert(CbsPairPositiveObservationStorage<CbsPackedActorPairEstimateSlots>);
static_assert(CbsPairRetainedIdentityStorage<CbsPackedActorPairEstimateSlots>);
} // namespace rgn::coordination_detail
