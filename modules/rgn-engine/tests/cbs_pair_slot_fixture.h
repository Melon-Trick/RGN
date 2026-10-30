#pragma once
#include <rgn/motion/control/cbs/pairs/pair_estimate_slots.h>

#include <array>
#include <bit>
#include <cstdint>
#include <iostream>
#include <limits>
#include <memory_resource>
#include <optional>
#include <stdexcept>
#include <type_traits>
namespace cbs_test::pair_slot {
using namespace rgn::coordination_detail;
static_assert(!std::is_copy_constructible_v<CbsPairEstimateSlots>);
static_assert(!std::is_move_constructible_v<CbsPairEstimateSlots>);

inline bool
matches(std::optional<CbsPairEstimate> observed, std::optional<double> expected, bool exact) {
    return observed && observed->exact == exact
           && observed->cost.has_value() == expected.has_value()
           && (!expected
               || std::bit_cast<std::uint64_t>(*observed->cost)
                      == std::bit_cast<std::uint64_t>(*expected));
}
template <class Slots, class Expand>
inline void payload(Slots& storage,
                    const CbsPairEstimateKey& key,
                    const CbsPairEstimateKey& first,
                    CbsPairEstimate aggregate,
                    CbsPairEstimate scalar,
                    const Expand& expand) {
    static_cast<void>(storage.probe(key, first, 0, 1, expand));
    storage.rememberMinimum(key, 0, aggregate, scalar);
    const auto copy = storage.probe(key, first, 0, 1, expand);
    if (!matches(copy.minimum, aggregate.cost, aggregate.exact)
        || !matches(copy.scalar, scalar.cost, scalar.exact))
        throw std::runtime_error("compact certificate payload or presence lost");
    storage.remember(first, CbsPairEstimateKind::route, 0, aggregate);
    if (!matches(storage.lookup(first, CbsPairEstimateKind::route, 0, 1, expand),
                 aggregate.cost,
                 aggregate.exact)
        || !matches(copy.minimum, aggregate.cost, aggregate.exact))
        throw std::runtime_error("compact scalar or retained value copy lost");
}
template <class Slots = CbsPairEstimateSlots>
inline void storedValueBits() {
    const std::array<std::optional<double>, 8> values{
        std::nullopt,
        0.,
        -0.,
        std::numeric_limits<double>::denorm_min(),
        std::numeric_limits<double>::max(),
        std::numeric_limits<double>::infinity(),
        std::bit_cast<double>(std::uint64_t{0x7ff8000000000042}),
        std::bit_cast<double>(std::uint64_t{0xfff8000000000053})};
    Slots storage(std::pmr::new_delete_resource());
    const CbsPairEstimateKey key{0, 1, 3, 1, 0, std::numeric_limits<std::uint64_t>::max()};
    const auto first = CbsPairSlotEncoding::firstScalar(CbsPairSlotEncoding::compact(key));
    std::size_t calls{};
    const auto expand = [&] { ++calls; };
    for (auto aggregate : values)
        for (auto scalar : values)
            for (bool aggregateExact : {false, true})
                for (bool scalarExact : {false, true})
                    payload(storage,
                            key,
                            first,
                            {aggregate, aggregateExact},
                            {scalar, scalarExact},
                            expand);
    if (calls != 3 * values.size() * values.size() * 4)
        throw std::runtime_error("compact values changed the charged read contract");
}
struct IdentityKeys {
    CbsPairEstimateKey minimum, scalar;
    std::size_t hash;
};
inline IdentityKeys
identity(std::uint64_t actor, unsigned a, unsigned b, unsigned mode, std::uint64_t tick) {
    const auto maskA =
        (std::uint64_t{1} << a) | (mode != 0 ? std::uint64_t{1} << ((a + 1) % 64) : 0);
    const auto maskB =
        (std::uint64_t{1} << b) | (mode != 1 ? std::uint64_t{1} << ((b + 1) % 64) : 0);
    const CbsPairEstimateKey key{actor,
                                 7,
                                 maskA,
                                 maskB,
                                 std::has_single_bit(maskA) ? tick : 0,
                                 std::has_single_bit(maskB) ? tick : 0};
    const CbsPairEstimateKey first{key[0],
                                   key[1],
                                   static_cast<std::uint64_t>(std::countr_zero(maskA)),
                                   static_cast<std::uint64_t>(std::countr_zero(maskB)),
                                   key[4],
                                   key[5]};
    if (CbsPairSlotEncoding::firstScalar(CbsPairSlotEncoding::compact(key)) != first)
        throw std::runtime_error("decoded first scalar changed public route/tick identity");
    return {key, first, CbsPairQueryIdentity::slot(first)};
}
inline void certificates(CbsPairMinimumProbe probe, std::optional<double> value, bool exact) {
    if (!probe.minimum || probe.minimum->exact || probe.minimum->cost != 2.5 || !probe.scalar
        || probe.scalar->exact != exact || probe.scalar->cost.has_value() != value.has_value())
        throw std::runtime_error("certificate identity lost");
    if (value
        && std::bit_cast<std::uint64_t>(*value)
               != std::bit_cast<std::uint64_t>(*probe.scalar->cost))
        throw std::runtime_error("scalar cost bits lost");
}
inline void
scalarReuse(std::optional<CbsPairEstimate> scalar, std::optional<double> value, bool exact) {
    if (!scalar || scalar->cost != value || scalar->exact != exact)
        throw std::runtime_error("ordinary scalar reuse lost");
}
template <class Slots, class Expand>
inline void collisionsAndCopy(Slots& storage,
                              const IdentityKeys& keys,
                              CbsPairEstimate copied,
                              std::optional<double> value,
                              bool exact,
                              const Expand& expand) {
    auto other = keys.scalar;
    other[4] ^= 1;
    if (storage.lookup(other, CbsPairEstimateKind::route, keys.hash, 1, expand))
        throw std::runtime_error("scalar tick collision accepted");
    auto different = keys.minimum;
    different[0] ^= 1;
    if (storage.probe(different, keys.scalar, keys.hash, 1, expand).minimum)
        throw std::runtime_error("aggregate identity collision accepted");
    storage.remember(other, CbsPairEstimateKind::route, keys.hash, {3., true});
    if (copied.cost != value || copied.exact != exact)
        throw std::runtime_error("probe borrowed an evicted entry");
}
template <class Slots, class Expand>
inline void identityPayload(Slots& storage,
                            const IdentityKeys& keys,
                            std::optional<double> value,
                            bool exact,
                            const Expand& expand) {
    static_cast<void>(storage.probe(keys.minimum, keys.scalar, keys.hash, 1, expand));
    storage.rememberMinimum(keys.minimum, keys.hash, {2.5, false}, {value, exact});
    const auto probe = storage.probe(keys.minimum, keys.scalar, keys.hash, 1, expand);
    certificates(probe, value, exact);
    scalarReuse(storage.lookup(keys.scalar, CbsPairEstimateKind::route, keys.hash, 1, expand),
                value,
                exact);
    collisionsAndCopy(storage, keys, *probe.scalar, value, exact, expand);
}
template <class Slots, class Expand>
inline std::size_t
identityPayloads(Slots& storage, const IdentityKeys& keys, const Expand& expand) {
    const std::array<std::optional<double>, 5> values{
        std::nullopt, 0., -0., 1.25, std::numeric_limits<double>::max()};
    std::size_t checked{};
    for (auto value : values)
        for (bool exact : {false, true}) {
            identityPayload(storage, keys, value, exact, expand);
            ++checked;
        }
    return checked;
}
template <class Slots = CbsPairEstimateSlots,
          std::uint64_t actorMaximum = std::numeric_limits<std::uint64_t>::max()>
inline void verify() {
    static_assert(!std::is_copy_constructible_v<Slots>);
    static_assert(!std::is_move_constructible_v<Slots>);
    storedValueBits<Slots>();
    std::size_t checked{}, calls{};
    const auto expand = [&] { ++calls; };
    Slots storage(std::pmr::new_delete_resource());
    const std::array<std::uint64_t, 4> ticks{
        0, 2, std::uint64_t{1} << 63, std::numeric_limits<std::uint64_t>::max()};
    for (unsigned a = 0; a < 64; ++a)
        for (unsigned b = 0; b < 64; ++b)
            for (unsigned mode = 0; mode < 3; ++mode)
                for (auto tick : ticks)
                    checked +=
                        identityPayloads(storage, identity(actorMaximum, a, b, mode, tick), expand);
    if (calls != 5 * checked)
        throw std::runtime_error("physical slot reads were not charged once");
    std::cout << "identities=" << checked << " charged_reads=" << calls
              << "; all 64 mask bits, full singleton ticks, both certificate kinds, signed zero, "
                 "noPath, collisions and copied lifetime passed\n";
}
} // namespace cbs_test::pair_slot
