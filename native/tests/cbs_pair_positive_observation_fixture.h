#pragma once
#include <rgn/motion/control/cbs/pair_estimate_slots.h>
#include <rgn/motion/control/reservation_pair_estimate_contract.h>
#include <rgn/motion/control/reservation_pair_positive_observation_contract.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <optional>

#include "cbs_difference_bounds_fixture.h"
#include "cbs_pair_metadata_fixture.h"
#include "cbs_pair_slot_fixture.h"
namespace cbs_test::pair_positive_observation {
using namespace rgn::coordination_detail;
using pair_metadata::require;

struct CompletePort {
    bool retainsComplete(CbsPairEstimateKey, CbsPairEstimateKind, std::size_t) const noexcept;
};
struct MissingPositive : CompletePort {};
struct ThrowingRecord : CompletePort {
    void recordPositive(CbsPairEstimateKey, CbsPairEstimateKind, std::size_t);
    bool retainsPositive(CbsPairEstimateKey, CbsPairEstimateKind, std::size_t) const noexcept;
};
struct WrongRecord : CompletePort {
    bool recordPositive(CbsPairEstimateKey, CbsPairEstimateKind, std::size_t) noexcept;
    bool retainsPositive(CbsPairEstimateKey, CbsPairEstimateKind, std::size_t) const noexcept;
};
struct MutablePositive : CompletePort {
    void recordPositive(CbsPairEstimateKey, CbsPairEstimateKind, std::size_t) noexcept;
    bool retainsPositive(CbsPairEstimateKey, CbsPairEstimateKind, std::size_t) noexcept;
};
struct ThrowingPositive : CompletePort {
    void recordPositive(CbsPairEstimateKey, CbsPairEstimateKind, std::size_t) noexcept;
    bool retainsPositive(CbsPairEstimateKey, CbsPairEstimateKind, std::size_t) const;
};
static_assert(!CbsPairPositiveObservationStorage<MissingPositive>);
static_assert(!CbsPairPositiveObservationStorage<ThrowingRecord>);
static_assert(!CbsPairPositiveObservationStorage<WrongRecord>);
static_assert(!CbsPairPositiveObservationStorage<MutablePositive>);
static_assert(!CbsPairPositiveObservationStorage<ThrowingPositive>);
template <class Slots>
inline void positiveAliases(Slots& slots, const cbs_test::pair_slot::IdentityKeys& keys) {
    for (std::size_t w = 0; w < 6; ++w) {
        auto other = keys.minimum;
        other[w] ^= 1;
        slots.recordPositive(other, CbsPairEstimateKind::mask, keys.hash);
        require(!slots.retainsPositive(other, CbsPairEstimateKind::mask, keys.hash),
                "full-key collision acquired provenance");
        other = keys.scalar;
        other[w] ^= 1;
        slots.recordPositive(other, CbsPairEstimateKind::route, keys.hash);
        require(!slots.retainsPositive(other, CbsPairEstimateKind::route, keys.hash),
                "scalar collision acquired provenance");
    }
}
template <class Slots>
inline void positivePublication(Slots& slots,
                                const cbs_test::pair_slot::IdentityKeys& keys,
                                CbsPairEstimate minimum,
                                CbsPairEstimate first,
                                std::size_t& paid) {
    slots.rememberMinimum(keys.minimum, keys.hash, minimum, first);
    require(!slots.retainsPositive(keys.minimum, CbsPairEstimateKind::mask, keys.hash)
                && !slots.retainsPositive(keys.scalar, CbsPairEstimateKind::route, keys.hash),
            "publication reused provenance");
    slots.recordPositive(keys.minimum, CbsPairEstimateKind::mask, keys.hash);
    require(slots.retainsPositive(keys.minimum, CbsPairEstimateKind::mask, keys.hash)
                    == (minimum.exact && minimum.cost.has_value())
                && !slots.retainsPositive(keys.scalar, CbsPairEstimateKind::route, keys.hash),
            "aggregate observation leaked into scalar");
    slots.recordPositive(keys.scalar, CbsPairEstimateKind::route, keys.hash);
    positiveAliases(slots, keys);
    const auto copied = slots.probe(keys.minimum, keys.scalar, keys.hash, 1, [&] { ++paid; });
    require(pair_slot::matches(copied.minimum, minimum.cost, minimum.exact)
                && pair_slot::matches(copied.scalar, first.cost, first.exact),
            "provenance changed paid certificates");
    require(slots.retainsPositive(keys.minimum, CbsPairEstimateKind::mask, keys.hash)
                    == (minimum.exact && minimum.cost.has_value())
                && slots.retainsPositive(keys.scalar, CbsPairEstimateKind::route, keys.hash)
                       == (first.exact && first.cost.has_value()),
            "independent provenance changed");
    slots.rememberMinimum(keys.minimum, keys.hash, minimum, first);
    require(!slots.retainsPositive(keys.minimum, CbsPairEstimateKind::mask, keys.hash)
                && !slots.retainsPositive(keys.scalar, CbsPairEstimateKind::route, keys.hash),
            "same-key republication kept provenance");
    slots.recordPositive(keys.scalar, CbsPairEstimateKind::route, keys.hash);
    slots.remember(keys.scalar, CbsPairEstimateKind::route, keys.hash, first);
    require(!slots.retainsPositive(keys.scalar, CbsPairEstimateKind::route, keys.hash),
            "scalar publication kept provenance");
}
template <class Slots>
inline std::size_t positivePayloads(Slots& slots,
                                    const cbs_test::pair_slot::IdentityKeys& keys,
                                    unsigned mode,
                                    std::size_t& paid) {
    const auto cost = mode == 0   ? std::optional<double>{-0.}
                      : mode == 1 ? std::optional<double>{2.5}
                                  : std::nullopt;
    for (bool complete : {false, true})
        for (bool firstComplete : {false, true})
            positivePublication(slots, keys, {cost, complete}, {cost, firstComplete}, paid);
    return 4;
}
template <class Slots>
inline std::size_t positiveIdentities(std::uint64_t actor) {
    cbs_test::difference_bounds::BoundedMemory memory(Slots::entryBytes);
    std::size_t checked{}, paid{};
    {
        Slots slots(&memory);
        slots.recordPositive({0, 1, 0, 1, 0, 0}, CbsPairEstimateKind::route, 0);
        require(!slots.retainsPositive({0, 1, 0, 1, 0, 0}, CbsPairEstimateKind::route, 0)
                    && memory.peak == 0,
                "observation admitted empty storage");
        static_cast<void>(
            slots.lookup({0, 1, 0, 1, 0, 0}, CbsPairEstimateKind::route, 0, 1, [&] { ++paid; }));
        slots.metadataWords().write(0, 0x78654321U);
        constexpr std::array<std::uint64_t, 4> ticks{
            0, 2, std::uint64_t{1} << 63, std::numeric_limits<std::uint64_t>::max()};
        for (unsigned a = 0; a < 64; ++a)
            for (unsigned b = 0; b < 64; ++b)
                for (unsigned mode = 0; mode < 3; ++mode)
                    for (auto tick : ticks)
                        checked +=
                            positivePayloads(slots,
                                             cbs_test::pair_slot::identity(actor, a, b, mode, tick),
                                             mode,
                                             paid);
        require(paid == 1 + checked && memory.peak == Slots::entryBytes
                    && slots.metadataWords().read(0) == 0x78654321U,
                "provenance changed charge/pool/metadata words");
    }
    require(memory.liveBytes() == 0, "provenance extended cache ownership");
    return checked;
}
inline void verify() {
    static_assert(CbsPairEstimateSlots::entryBytes == 64);
    static_assert(CbsPackedActorPairEstimateSlots::entryBytes == 56);
    const auto n =
        positiveIdentities<CbsPairEstimateSlots>(std::numeric_limits<std::uint64_t>::max())
        + positiveIdentities<CbsPackedActorPairEstimateSlots>(
            std::numeric_limits<std::uint32_t>::max());
    require(n == 393216, "provenance coverage changed");
    std::cout << "positive_observation_cases=" << n
              << " structural_refusals=5 layouts=2 extra_pool_bytes=0\n";
}

} // namespace cbs_test::pair_positive_observation
