#pragma once
#include <rgn/motion/control/reservation_pair_retained_identity_contract.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <memory_resource>

#include "cbs_pair_metadata_fixture.h"
#include "cbs_pair_slot_fixture.h"
namespace cbs_test::pair_retained_identity {
using namespace rgn::coordination_detail;
using pair_metadata::require;
struct Missing {};
struct Mutable {
    bool retainsComplete(CbsPairEstimateKey, CbsPairEstimateKind, std::size_t) noexcept;
};
struct Throwing {
    bool retainsComplete(CbsPairEstimateKey, CbsPairEstimateKind, std::size_t) const;
};
struct WrongResult {
    int retainsComplete(CbsPairEstimateKey, CbsPairEstimateKind, std::size_t) const noexcept;
};
static_assert(!CbsPairRetainedIdentityStorage<Missing>);
static_assert(!CbsPairRetainedIdentityStorage<Mutable>);
static_assert(!CbsPairRetainedIdentityStorage<Throwing>);
static_assert(!CbsPairRetainedIdentityStorage<WrongResult>);
static_assert(CbsPairRetainedIdentityStorage<CbsPairEstimateSlots>);
static_assert(CbsPairRetainedIdentityStorage<CbsPackedActorPairEstimateSlots>);

template <class Slots>
inline void unadmitted() {
    difference_bounds::BoundedMemory memory(0);
    Slots owner(&memory);
    const Slots& readonly = owner;
    for (std::size_t hash : {std::size_t{0}, std::numeric_limits<std::size_t>::max()})
        for (auto kind : {CbsPairEstimateKind::route, CbsPairEstimateKind::mask})
            require(!readonly.retainsComplete({0, 1, 3, 1, 0, 0}, kind, hash),
                    "identity metadata admitted an empty owner");
    pair_metadata::refusals<Slots>();
    require(memory.peak == 0 && readonly.metadataWords().size() == 0,
            "identity metadata allocated without a paid read");
}

template <class Slots>
inline void aliases(const Slots& owner, const pair_slot::IdentityKeys& keys) {
    for (std::size_t word = 0; word < keys.minimum.size(); ++word) {
        auto other = keys.minimum;
        other[word] ^= 1;
        require(!owner.retainsComplete(other, CbsPairEstimateKind::mask, keys.hash),
                "aggregate identity metadata accepted a full-key collision");
        other = keys.scalar;
        other[word] ^= 1;
        require(!owner.retainsComplete(other, CbsPairEstimateKind::route, keys.hash),
                "scalar identity metadata accepted a full-key collision");
    }
}

template <class Slots, class Expand>
inline void publication(Slots& owner,
                        const pair_slot::IdentityKeys& keys,
                        CbsPairEstimate minimum,
                        CbsPairEstimate first,
                        const Expand& expand) {
    owner.rememberMinimum(keys.minimum, keys.hash, minimum, first);
    const Slots& readonly = owner;
    require(readonly.retainsComplete(keys.minimum, CbsPairEstimateKind::mask, keys.hash)
                    == minimum.exact
                && readonly.retainsComplete(keys.scalar, CbsPairEstimateKind::route, keys.hash)
                       == first.exact,
            "identity metadata confused scalar and aggregate completeness");
    aliases(readonly, keys);
    const auto paid = owner.probe(keys.minimum, keys.scalar, keys.hash, 1, expand);
    require(pair_slot::matches(paid.minimum, minimum.cost, minimum.exact)
                && pair_slot::matches(paid.scalar, first.cost, first.exact),
            "metadata changed the subsequent paid certificates");
    auto evicted = keys.scalar;
    evicted[4] ^= 1;
    owner.remember(evicted, CbsPairEstimateKind::route, keys.hash, first);
    require(!readonly.retainsComplete(keys.minimum, CbsPairEstimateKind::mask, keys.hash)
                && !readonly.retainsComplete(keys.scalar, CbsPairEstimateKind::route, keys.hash)
                && readonly.retainsComplete(evicted, CbsPairEstimateKind::route, keys.hash)
                       == first.exact,
            "metadata revived an evicted identity");
    require(
        pair_slot::matches(owner.lookup(evicted, CbsPairEstimateKind::route, keys.hash, 1, expand),
                           first.cost,
                           first.exact)
            && pair_slot::matches(paid.minimum, minimum.cost, minimum.exact),
        "metadata altered a retained certificate copy");
}

template <class Slots>
inline std::size_t
payloads(Slots& owner, const pair_slot::IdentityKeys& keys, unsigned mode, std::size_t& paid) {
    const auto expand = [&] { ++paid; };
    const auto cost = mode == 0   ? std::optional<double>{-0.}
                      : mode == 1 ? std::optional<double>{1.25}
                                  : std::nullopt;
    std::size_t checked{};
    for (bool complete : {false, true})
        for (bool scalarComplete : {false, true}) {
            publication(owner, keys, {cost, complete}, {cost, scalarComplete}, expand);
            ++checked;
        }
    return checked;
}

template <class Slots>
inline std::size_t identities(std::uint64_t actor) {
    difference_bounds::BoundedMemory memory(Slots::entryBytes);
    std::size_t checked{}, paid{};
    {
        Slots owner(&memory);
        const auto expand = [&] { ++paid; };
        static_cast<void>(
            owner.lookup({0, 1, 0, 1, 0, 0}, CbsPairEstimateKind::route, 0, 1, expand));
        owner.metadataWords().write(0, 0x87654321U);
        constexpr std::array<std::uint64_t, 4> ticks{
            0, 2, std::uint64_t{1} << 63, std::numeric_limits<std::uint64_t>::max()};
        for (unsigned a = 0; a < 64; ++a)
            for (unsigned b = 0; b < 64; ++b)
                for (unsigned mode = 0; mode < 3; ++mode)
                    for (auto tick : ticks)
                        checked += payloads(
                            owner, pair_slot::identity(actor, a, b, mode, tick), mode, paid);
        require(paid == 1 + 2 * checked && memory.peak == Slots::entryBytes
                    && owner.metadataWords().read(0) == 0x87654321U,
                "metadata charged work, grew storage or changed private words");
    }
    require(memory.liveBytes() == 0, "identity metadata retained the owner allocation");
    return checked;
}

inline void malformed() {
    CbsPackedActorPairEstimateSlots owner(std::pmr::new_delete_resource());
    const CbsPairEstimateKey key{0, 1, 3, 1, 0, 0};
    const auto first = CbsPairSlotEncoding::firstScalar(CbsPairSlotEncoding::compact(key));
    static_cast<void>(owner.probe(key, first, 0, 1, [] {}));
    owner.rememberMinimum(key, 0, {2., true}, {1., true});
    for (const auto& invalid :
         std::array<CbsPairEstimateKey, 5>{{{0, 1, 0, 1, 0, 0},
                                            {0, 1, 1, 1, 0, 0},
                                            {0, 1, 3, 1, 1, 0},
                                            {0, 1, 3, 3, 0, 1},
                                            {std::uint64_t{1} << 32, 1, 3, 1, 0, 0}}})
        require(!owner.retainsComplete(invalid, CbsPairEstimateKind::mask, 0),
                "invalid aggregate identity reached compact decoding");
    for (auto kind : {CbsPairEstimateKind::empty,
                      CbsPairEstimateKind::maskNoPath,
                      CbsPairEstimateKind::maskPartial,
                      CbsPairEstimateKind::maskNoPathPartial})
        require(!owner.retainsComplete(key, kind, 0), "storage-only discriminator became a query");
}

inline void verify() {
    unadmitted<CbsPairEstimateSlots>();
    unadmitted<CbsPackedActorPairEstimateSlots>();
    const auto wide = identities<CbsPairEstimateSlots>(std::numeric_limits<std::uint64_t>::max());
    const auto packed =
        identities<CbsPackedActorPairEstimateSlots>(std::numeric_limits<std::uint32_t>::max());
    malformed();
    require(wide == 196608 && packed == wide && CbsPairEstimateSlots::entryBytes == 64
                && CbsPackedActorPairEstimateSlots::entryBytes == 56,
            "retained identity coverage or storage layout changed");
    std::cout << "retained_identity_cases=" << wide + packed
              << " structural_refusals=4 malformed_refusals=9 layouts=2\n";
}
} // namespace cbs_test::pair_retained_identity
