#pragma once
#include <rgn/motion/control/cbs/pairs/pair_estimate_slots.h>
#include <rgn/motion/control/cbs/pairs/pair_slot_encoding.h>
#include <rgn/motion/control/cbs/pairs/metadata_contract.h>
#include <rgn/planning/core/query_failure.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory_resource>
#include <new>
#include <optional>
#include <stdexcept>

#include "cbs_difference_bounds_fixture.h"
#include "cbs_pair_slot_fixture.h"
namespace cbs_test::pair_metadata {
using namespace rgn::coordination_detail;
inline void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
inline std::uint32_t wordAt(std::size_t index) {
    return std::numeric_limits<std::uint32_t>::max() ^ static_cast<std::uint32_t>(index);
}
template <class View>
inline void seed(const View& view) {
    for (std::size_t i = 0; i < view.size(); ++i) {
        require(view.read(i) == 0, "metadata not initialized");
        view.write(i, wordAt(i));
    }
}
template <class Slots, class Expand>
inline void certificates(
    Slots& owner, std::size_t cap, std::size_t hash, std::size_t index, const Expand& expand) {
    const CbsPairEstimateKey minimum{0, 1, 3, 1, 0, 0};
    const auto first = CbsPairSlotEncoding::firstScalar(CbsPairSlotEncoding::compact(minimum));
    owner.remember(first, CbsPairEstimateKind::route, hash, {double(index), index % 2 == 0});
    require(pair_slot::matches(owner.lookup(first, CbsPairEstimateKind::route, hash, cap, expand),
                               double(index),
                               index % 2 == 0),
            "metadata changed scalar certificate");
    const auto scalar = index % 3 ? std::optional<double>{-0.} : std::nullopt;
    owner.rememberMinimum(
        minimum, hash, {double(index) + .5, index % 2 == 0}, {scalar, index % 4 == 0});
    const auto probe = owner.probe(minimum, first, hash, cap, expand);
    require(pair_slot::matches(probe.minimum, double(index) + .5, index % 2 == 0)
                && pair_slot::matches(probe.scalar, scalar, index % 4 == 0),
            "metadata changed aggregate certificate");
    require(owner.metadataWords().read(hash) == wordAt(hash),
            "certificate overwrite destroyed metadata");
}
template <class Slots>
inline void allocation(Slots& owner, std::size_t cap, difference_bounds::BoundedMemory& memory) {
    const Slots& readonly = owner;
    static_assert(CbsPairMetadataOwner<Slots>);
    const auto initial = owner.metadataWords();
    require(initial.size() == 0 && readonly.metadataWords().size() == 0 && !initial.prefix(1)
                && memory.peak == 0,
            "metadata allocated before admission");
    std::size_t paid{};
    const auto expand = [&] { ++paid; };
    const CbsPairEstimateKey minimum{0, 1, 3, 1, 0, 0};
    const auto first = CbsPairSlotEncoding::firstScalar(CbsPairSlotEncoding::compact(minimum));
    static_cast<void>(owner.probe(minimum, first, 0, cap, expand));
    const auto entries = std::min(std::size_t{2048}, cap), bytes = entries * Slots::entryBytes;
    const auto data = owner.metadataWords();
    const auto snapshot = readonly.metadataWords();
    require(data.size() == entries && snapshot.size() == entries && memory.peak == bytes
                && paid == 1 && initial.size() == 0,
            "view capacity or PMR floor changed");
    seed(data);
    const auto copied = snapshot.read(entries - 1);
    for (std::size_t index = 0; index < 256; ++index)
        certificates(owner, cap, (index * 137) % entries, index, expand);
    for (std::size_t i = 0; i < entries; ++i)
        require(snapshot.read(i) == data.read(i), "const view detached from owner");
    require(copied == wordAt(entries - 1) && paid == 513 && memory.peak == bytes,
            "word operations allocated or added work");
    require(!data.prefix(entries + 1) && !data.prefix(std::numeric_limits<std::size_t>::max()),
            "oversized metadata prefix accepted");
}
template <class Slots>
inline void verifyStorage() {
    for (std::size_t cap : {1U, 7U, 16U, 4096U}) {
        difference_bounds::BoundedMemory memory(std::min(std::size_t{2048}, cap)
                                                * Slots::entryBytes);
        {
            Slots owner(&memory);
            allocation(owner, cap, memory);
        }
        require(memory.liveBytes() == 0, "metadata retained owner allocation");
    }
}

template <class Slots>
inline void refusal(std::size_t cap, rgn::PathStatus cancellation) {
    difference_bounds::BoundedMemory memory(0);
    Slots owner(&memory);
    std::size_t paid{};
    auto status = rgn::PathStatus::success;
    bool exhausted{};
    const auto expand = [&] {
        ++paid;
        if (cancellation != rgn::PathStatus::success)
            throw rgn::query_detail::QueryFailure(cancellation);
    };
    try {
        static_cast<void>(
            owner.lookup({0, 1, 0, 1, 0, 0}, CbsPairEstimateKind::route, 0, cap, expand));
    } catch (const rgn::query_detail::QueryFailure& error) {
        status = error.status;
    } catch (const std::bad_alloc&) {
        exhausted = true;
    }
    const auto expected = cancellation != rgn::PathStatus::success ? cancellation
                          : cap == 0                               ? rgn::PathStatus::budgetExceeded
                                                                   : rgn::PathStatus::success;
    require(status == expected
                && exhausted == (cap != 0 && cancellation == rgn::PathStatus::success) && paid == 1
                && memory.peak == 0 && owner.metadataWords().size() == 0,
            "refused admission exposed words or changed paid prefix");
}
template <class Slots>
inline void refusals() {
    for (std::size_t cap : {0U, 1U, 4096U})
        for (auto status : {rgn::PathStatus::success,
                            rgn::PathStatus::budgetExceeded,
                            rgn::PathStatus::cancelled})
            refusal<Slots>(cap, status);
}
template <class Write>
inline void rejectedPublication(const Write& write) {
    CbsPackedActorPairEstimateSlots owner(std::pmr::new_delete_resource());
    const CbsPairEstimateKey key{0, 1, 0, 1, 0, 0};
    const auto expand = [] {};
    static_cast<void>(owner.lookup(key, CbsPairEstimateKind::route, 0, 1, expand));
    owner.metadataWords().write(0, wordAt(0));
    owner.remember(key, CbsPairEstimateKind::route, 0, {9., true});
    auto status = rgn::PathStatus::success;
    try {
        write(owner);
    } catch (const rgn::query_detail::QueryFailure& error) {
        status = error.status;
    }
    require(status == rgn::PathStatus::invalidRequest && owner.metadataWords().read(0) == wordAt(0)
                && pair_slot::matches(
                    owner.lookup(key, CbsPairEstimateKind::route, 0, 1, expand), 9., true),
            "rejected publication changed metadata or certificate");
}
inline void rejectedPublications() {
    const CbsPairEstimateKey invalid{std::uint64_t{1} << 32, 1, 3, 1, 0, 0};
    rejectedPublication(
        [&](auto& owner) { owner.remember(invalid, CbsPairEstimateKind::route, 0, {3., true}); });
    rejectedPublication(
        [&](auto& owner) { owner.rememberMinimum(invalid, 0, {3., true}, {1., false}); });
}

inline void verify() {
    require(CbsPairEstimateSlots::entryBytes == 64
                && CbsPackedActorPairEstimateSlots::entryBytes == 56,
            "metadata grew cache extent");
    refusals<CbsPairEstimateSlots>();
    refusals<CbsPackedActorPairEstimateSlots>();
    rejectedPublications();
    verifyStorage<CbsPairEstimateSlots>();
    verifyStorage<CbsPackedActorPairEstimateSlots>();
}
} // namespace cbs_test::pair_metadata
