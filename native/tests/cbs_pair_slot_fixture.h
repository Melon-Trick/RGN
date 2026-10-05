#pragma once
#include <rgn/motion/control/cbs/pair_estimate_slots.h>

#include <array>
#include <bit>
#include <cmath>
#include <iostream>
#include <limits>
#include <memory_resource>
#include <stdexcept>
#include <type_traits>
namespace cbs_test::pair_slot {
using namespace rgn::coordination_detail;
static_assert(!std::is_copy_constructible_v<CbsPairEstimateSlots>);
static_assert(!std::is_move_constructible_v<CbsPairEstimateSlots>);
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
    const auto matches =
        [](std::optional<CbsPairEstimate> observed, std::optional<double> expected, bool exact) {
            return observed && observed->exact == exact
                   && observed->cost.has_value() == expected.has_value()
                   && (!expected
                       || std::bit_cast<std::uint64_t>(*observed->cost)
                              == std::bit_cast<std::uint64_t>(*expected));
        };
    Slots storage(std::pmr::new_delete_resource());
    const CbsPairEstimateKey key{0, 1, 3, 1, 0, std::numeric_limits<std::uint64_t>::max()};
    const auto first = CbsPairSlotEncoding::firstScalar(CbsPairSlotEncoding::compact(key));
    std::size_t calls{};
    const auto expand = [&] { ++calls; };
    for (auto aggregate : values)
        for (auto scalar : values)
            for (bool aggregateExact : {false, true})
                for (bool scalarExact : {false, true}) {
                    static_cast<void>(storage.probe(key, first, 0, 1, expand));
                    storage.rememberMinimum(
                        key, 0, {aggregate, aggregateExact}, {scalar, scalarExact});
                    const auto copy = storage.probe(key, first, 0, 1, expand);
                    if (!matches(copy.minimum, aggregate, aggregateExact)
                        || !matches(copy.scalar, scalar, scalarExact))
                        throw std::runtime_error("compact certificate payload or presence lost");
                    storage.remember(
                        first, CbsPairEstimateKind::route, 0, {aggregate, aggregateExact});
                    if (!matches(storage.lookup(first, CbsPairEstimateKind::route, 0, 1, expand),
                                 aggregate,
                                 aggregateExact)
                        || !matches(copy.minimum, aggregate, aggregateExact))
                        throw std::runtime_error("compact scalar or retained value copy lost");
                }
    if (calls != 3 * values.size() * values.size() * 4)
        throw std::runtime_error("compact values changed the charged read contract");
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
    const std::array<std::optional<double>, 5> values{
        std::nullopt, 0., -0., 1.25, std::numeric_limits<double>::max()};
    for (unsigned a = 0; a < 64; ++a)
        for (unsigned b = 0; b < 64; ++b)
            for (unsigned mode = 0; mode < 3; ++mode)
                for (auto tick : ticks) {
                    const auto maskA = (std::uint64_t{1} << a)
                                       | (mode != 0 ? std::uint64_t{1} << ((a + 1) % 64) : 0);
                    const auto maskB = (std::uint64_t{1} << b)
                                       | (mode != 1 ? std::uint64_t{1} << ((b + 1) % 64) : 0);
                    const CbsPairEstimateKey key{actorMaximum,
                                                 7,
                                                 maskA,
                                                 maskB,
                                                 std::has_single_bit(maskA) ? tick : 0,
                                                 std::has_single_bit(maskB) ? tick : 0};
                    const CbsPairEstimateKey first{
                        key[0],
                        key[1],
                        static_cast<std::uint64_t>(std::countr_zero(maskA)),
                        static_cast<std::uint64_t>(std::countr_zero(maskB)),
                        key[4],
                        key[5]};
                    if (CbsPairSlotEncoding::firstScalar(CbsPairSlotEncoding::compact(key))
                        != first)
                        throw std::runtime_error(
                            "decoded first scalar changed public route/tick identity");
                    const auto hash = CbsPairQueryIdentity::slot(first);
                    for (auto value : values)
                        for (bool exact : {false, true}) {
                            static_cast<void>(storage.probe(key, first, hash, 1, expand));
                            storage.rememberMinimum(key, hash, {2.5, false}, {value, exact});
                            auto probe = storage.probe(key, first, hash, 1, expand);
                            if (!probe.minimum || probe.minimum->exact || probe.minimum->cost != 2.5
                                || !probe.scalar || probe.scalar->exact != exact
                                || probe.scalar->cost.has_value() != value.has_value())
                                throw std::runtime_error("certificate identity lost");
                            if (value
                                && std::bit_cast<std::uint64_t>(*value)
                                       != std::bit_cast<std::uint64_t>(*probe.scalar->cost))
                                throw std::runtime_error("scalar cost bits lost");
                            auto scalar =
                                storage.lookup(first, CbsPairEstimateKind::route, hash, 1, expand);
                            if (!scalar || scalar->cost != value || scalar->exact != exact)
                                throw std::runtime_error("ordinary scalar reuse lost");
                            auto other = first;
                            other[4] ^= 1;
                            if (storage.lookup(other, CbsPairEstimateKind::route, hash, 1, expand))
                                throw std::runtime_error("scalar tick collision accepted");
                            auto different = key;
                            different[0] ^= 1;
                            if (storage.probe(different, first, hash, 1, expand).minimum)
                                throw std::runtime_error("aggregate identity collision accepted");
                            const auto copied = *probe.scalar;
                            storage.remember(other, CbsPairEstimateKind::route, hash, {3., true});
                            if (copied.cost != value || copied.exact != exact)
                                throw std::runtime_error("probe borrowed an evicted entry");
                            ++checked;
                        }
                }
    if (calls != 5 * checked)
        throw std::runtime_error("physical slot reads were not charged once");
    std::cout << "identities=" << checked << " charged_reads=" << calls
              << "; all 64 mask bits, full singleton ticks, both certificate kinds, signed zero, "
                 "noPath, collisions and copied lifetime passed\n";
}

} // namespace cbs_test::pair_slot
