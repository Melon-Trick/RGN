#pragma once
#include <rgn/motion/control/cbs/difference_bounds_layout.h>
#include <rgn/motion/control/reservation_delay_bands.h>

#include <array>
#include <type_traits>

#include "cbs_difference_bounds_fixture.h"
namespace cbs_test::bounded_storage {
using Bound = rgn::coordination_detail::ReservationDifferenceBound;
using Bands = rgn::coordination_detail::ReservationDelayBands;
using Small = rgn::coordination_detail::ReservationBoundedInt16DifferenceBoundsLayout;
using Wide = rgn::coordination_detail::ReservationZeroDiagonalDifferenceBoundsLayout;
using Dense = rgn::coordination_detail::ReservationDenseDifferenceBoundsView;
using Values = std::pmr::vector<Bound>;
template <class View>
void logical(const Values& wide, const View& compact, std::size_t count) {
    for (std::size_t a = 0; a < count; ++a)
        for (std::size_t b = 0; b < count; ++b)
            if (wide[a * count + b] != compact.get(a, b))
                throw std::runtime_error("certified width lost a logical int64 value");
}
template <class View>
void propagate(const Bands& bands, Values& wide, const View& compact, std::size_t count) {
    std::vector<std::size_t> a(count), b(count);
    std::size_t ac{}, bc{};
    const bool av = bands.propagate(
        wide,
        [&](std::size_t i) { return a[i]; },
        [&](std::size_t i, std::size_t v) {
            a[i] = v;
            return true;
        },
        [&] { ++ac; });
    const bool bv = bands.propagate(
        compact,
        [&](std::size_t i) { return b[i]; },
        [&](std::size_t i, std::size_t v) {
            b[i] = v;
            return true;
        },
        [&] { ++bc; });
    if (av != bv || a != b || ac != bc)
        throw std::runtime_error("certified width changed propagation ticks or work");
}
template <class Layout>
void numeric(const Layout& layout, std::size_t count, std::size_t maximum, std::size_t& cases) {
    auto* memory = std::pmr::new_delete_resource();
    Bands bands(count, maximum, memory);
    Values original(memory);
    bands.initialize(original);
    std::pmr::vector<typename Layout::Storage> compact(memory);
    bands.initialize(compact, layout);
    const auto cap = static_cast<Bound>(maximum);
    for (Bound gap : {-cap, -cap + 1, Bound{0}, Bound{1}, cap - 1, cap, cap + 1})
        for (bool lower : {false, true}) {
            const Bands::Band band = lower ? Bands::Band{0, count - 1, 1 - gap, 1 - gap}
                                           : Bands::Band{count - 1, 0, gap - 1, gap - 1};
            auto a = original;
            auto b = compact;
            std::size_t ac{}, bc{};
            const bool av = bands.constrain(a, band, lower, [&] { ++ac; });
            const auto view = layout.view(b, count);
            const bool bv = bands.constrain(view, band, lower, [&] { ++bc; });
            if (av != bv || ac != bc)
                throw std::runtime_error("certified width changed constraint admission");
            logical(a, view, count);
            if (av) {
                propagate(bands, a, view, count);
                if ((a <=> original) != (b <=> compact))
                    throw std::runtime_error("signed width changed canonical ordering");
            }
            for (std::size_t limit : {0U, 1U, 3U, 7U})
                for (auto status : {rgn::PathStatus::budgetExceeded, rgn::PathStatus::cancelled}) {
                    auto x = original;
                    auto y = compact;
                    const auto first = difference_bounds::refusedPrefix(
                        bands, Dense(x, count), band, lower, limit, status);
                    const auto v = layout.view(y, count);
                    const auto second =
                        difference_bounds::refusedPrefix(bands, v, band, lower, limit, status);
                    if (first != second)
                        throw std::runtime_error("certified width changed the paid refusal prefix");
                    logical(x, v, count);
                }
            ++cases;
        }
}
inline void numerical() {
    std::size_t cases{}, dispatches{};
    for (std::size_t count : {2U, 3U, 8U})
        for (std::size_t maximum : {std::size_t{7},
                                    std::size_t{32766},
                                    std::size_t{32767},
                                    std::size_t{32768},
                                    std::size_t{2147483647} / 4,
                                    std::size_t(std::numeric_limits<Bound>::max() / 4)}) {
            rgn::coordination_detail::withCbsDifferenceBoundsLayout(
                maximum, [&](const auto& layout) {
                    using Storage = typename std::remove_cvref_t<decltype(layout)>::Storage;
                    if ((sizeof(Storage) == 2) != (maximum <= 32767))
                        throw std::runtime_error("width dispatch failed its certified boundary");
                    numeric(layout, count, maximum, cases);
                    ++dispatches;
                    return true;
                });
        }
    if (cases != 252 || dispatches != 18)
        throw std::runtime_error("certified width numeric campaign incomplete");
    std::cout << "certified_width_numeric_cases=" << cases << " refusal_prefixes=" << cases * 8
              << " dispatches=" << dispatches << '\n';
}
inline void differential(std::size_t count, std::uint32_t seed) {
    auto* memory = std::pmr::new_delete_resource();
    Bands bands(count, 32767, memory);
    Values original(memory);
    bands.initialize(original);
    std::pmr::vector<std::int16_t> compact(memory);
    bands.initialize(compact, Small{});
    const auto sample = [&] {
        seed = seed * 1664525U + 1013904223U;
        return seed >> 8U;
    };
    for (std::size_t step = 0; step < 96; ++step) {
        const auto from = sample() % count, to = (from + 1 + sample() % (count - 1)) % count;
        const auto gap = static_cast<Bound>(sample() % 65536U) - 32767;
        const bool lower = (sample() & 1U) != 0;
        const Bands::Band band = lower ? Bands::Band{from, to, 1 - gap, 1 - gap}
                                       : Bands::Band{to, from, gap - 1, gap - 1};
        auto a = original;
        auto b = compact;
        std::size_t ac{}, bc{};
        const bool av = bands.constrain(a, band, lower, [&] { ++ac; });
        const auto view = Small{}.view(b, count);
        const bool bv = bands.constrain(view, band, lower, [&] { ++bc; });
        if (av != bv || ac != bc)
            throw std::runtime_error("width insertion differs from dense");
        logical(a, view, count);
        if (av) {
            propagate(bands, a, view, count);
            if ((a <=> original) != (b <=> compact))
                throw std::runtime_error("width insertion changed state ordering");
            original = std::move(a);
            compact = std::move(b);
        }
    }
}
template <class Layout>
void admit(std::size_t count, std::size_t budget, std::size_t expected, const Layout& layout) {
    difference_bounds::BoundedMemory memory(budget);
    Bands bands(count, 32767, &memory);
    std::pmr::vector<typename Layout::Storage> values(&memory);
    bool refused{};
    try {
        bands.initialize(values, layout);
    } catch (const std::bad_alloc&) {
        refused = true;
    }
    if (refused != (expected > budget) || memory.peak != (refused ? 0 : expected))
        throw std::runtime_error("bounded carrier changed actual PMR admission");
}
inline void memory() {
    std::size_t cases{};
    for (std::size_t count : {1U, 2U, 3U, 8U, 12U, 24U, 64U}) {
        const auto extent = difference_bounds::admittedExtent(Wide{}, count),
                   wide = extent * sizeof(Bound), small = extent * sizeof(std::int16_t);
        for (std::size_t bytes :
             std::array<std::size_t, 4>{small ? small - 1 : 0, small, wide ? wide - 1 : 0, wide}) {
            admit(count, bytes, wide, Wide{});
            admit(count, bytes, small, Small{});
            cases += 2;
        }
        std::cout << "certified_count=" << count << " int64_bytes=" << wide
                  << " int16_bytes=" << small << '\n';
    }
    difference_bounds::BoundedMemory noMemory(0);
    Bands unsupported(24, 32768, &noMemory);
    std::pmr::vector<std::int16_t> values(&noMemory);
    bool refused{};
    try {
        unsupported.initialize(values, Small{});
    } catch (const rgn::query_detail::QueryFailure& f) {
        refused = f.status == rgn::PathStatus::budgetExceeded;
    }
    if (!refused || noMemory.peak || !values.empty())
        throw std::runtime_error("unsupported narrow cap allocated or silently truncated");
    if (cases != 56)
        throw std::runtime_error("certified width PMR campaign incomplete");
    std::cout << "certified_pmr_cases=" << cases << " unsupported_width_refusals=1\n";
}
inline void verify() {
    numerical();
    memory();
    for (std::size_t count : {2U, 3U, 8U, 12U, 24U, 28U, 64U})
        for (std::uint32_t seed : {17U, 81U, 2209U, 9191U})
            differential(count, seed);
    std::cout << "certified_width_insertions=2688\n";
}
} // namespace cbs_test::bounded_storage
