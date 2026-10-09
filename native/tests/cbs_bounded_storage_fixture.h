#pragma once
#include <rgn/motion/control/cbs/difference_bounds_layout.h>
#include <rgn/motion/control/cbs/relative_bands/delay_bands.h>

#include <array>
#include <type_traits>

#include "cbs_difference_bounds_fixture.h"
namespace cbs_test::bounded_storage {
using Bound = rgn::coordination_detail::ReservationDifferenceBound;
using Bands = rgn::coordination_detail::ReservationDelayBands;
using Byte = rgn::coordination_detail::ReservationBoundedInt8DifferenceBoundsLayout;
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
template <class View, class Words>
void refusalPrefixes(const Bands& bands,
                     const Values& original,
                     const Words& compact,
                     const View& layout,
                     std::size_t count,
                     const Bands::Band& band,
                     bool lower) {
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
            refusalPrefixes(bands, original, compact, layout, count, band, lower);
            ++cases;
        }
}
inline std::size_t expectedWidth(std::size_t maximum) {
    if (maximum <= 127)
        return 1;
    return maximum <= 32767 ? 2 : 8;
}
inline void numerical() {
    std::size_t cases{}, dispatches{};
    for (std::size_t count : {2U, 3U, 8U})
        for (std::size_t maximum : {std::size_t{7},
                                    std::size_t{126},
                                    std::size_t{127},
                                    std::size_t{128},
                                    std::size_t{32766},
                                    std::size_t{32767},
                                    std::size_t{32768},
                                    std::size_t{2147483647} / 4,
                                    std::size_t(std::numeric_limits<Bound>::max() / 4)}) {
            rgn::coordination_detail::withCbsDifferenceBoundsLayout(
                maximum, [&](const auto& layout) {
                    using Storage = typename std::remove_cvref_t<decltype(layout)>::Storage;
                    if (sizeof(Storage) != expectedWidth(maximum))
                        throw std::runtime_error("width dispatch failed its certified boundary");
                    numeric(layout, count, maximum, cases);
                    ++dispatches;
                    return true;
                });
        }
    if (cases != 378 || dispatches != 27)
        throw std::runtime_error("certified width numeric campaign incomplete");
    std::cout << "certified_width_numeric_cases=" << cases << " refusal_prefixes=" << cases * 8
              << " dispatches=" << dispatches << '\n';
}
template <class Layout>
void differential(std::size_t count,
                  std::uint32_t seed,
                  std::size_t maximum,
                  const Layout& layout) {
    auto* memory = std::pmr::new_delete_resource();
    Bands bands(count, maximum, memory);
    Values original(memory);
    bands.initialize(original);
    std::pmr::vector<typename Layout::Storage> compact(memory);
    bands.initialize(compact, layout);
    const auto sample = [&] {
        seed = seed * 1664525U + 1013904223U;
        return seed >> 8U;
    };
    for (std::size_t step = 0; step < 96; ++step) {
        const auto from = sample() % count, to = (from + 1 + sample() % (count - 1)) % count;
        const auto gap =
            static_cast<Bound>(sample() % (2 * maximum + 2)) - static_cast<Bound>(maximum);
        const bool lower = (sample() & 1U) != 0;
        const Bands::Band band = lower ? Bands::Band{from, to, 1 - gap, 1 - gap}
                                       : Bands::Band{to, from, gap - 1, gap - 1};
        auto a = original;
        auto b = compact;
        std::size_t ac{}, bc{};
        const bool av = bands.constrain(a, band, lower, [&] { ++ac; });
        const auto view = layout.view(b, count);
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
void admit(std::size_t count,
           std::size_t budget,
           std::size_t expected,
           const Layout& layout,
           std::size_t maximum = 32767) {
    difference_bounds::BoundedMemory memory(budget);
    {
        Bands bands(count, maximum, &memory);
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
    if (memory.liveBytes())
        throw std::runtime_error("matrix lease leaked");
}
template <class WideLayout, class SmallLayout>
std::size_t
memoryPair(const WideLayout& wideLayout, const SmallLayout& smallLayout, std::size_t maximum) {
    std::size_t cases{};
    for (std::size_t count : {1U, 2U, 3U, 8U, 12U, 24U, 64U}) {
        const auto extent = difference_bounds::admittedExtent(wideLayout, count),
                   wide = extent * sizeof(typename WideLayout::Storage),
                   small = extent * sizeof(typename SmallLayout::Storage);
        for (std::size_t bytes :
             std::array<std::size_t, 4>{small ? small - 1 : 0, small, wide ? wide - 1 : 0, wide}) {
            admit(count, bytes, wide, wideLayout, maximum);
            admit(count, bytes, small, smallLayout, maximum);
            cases += 2;
        }
        std::cout << "certified_count=" << count
                  << " wide_word=" << sizeof(typename WideLayout::Storage) << " wide_bytes=" << wide
                  << " compact_word=" << sizeof(typename SmallLayout::Storage)
                  << " compact_bytes=" << small << '\n';
    }
    return cases;
}
template <class Layout>
void unsupported(const Layout& layout, std::size_t maximum) {
    difference_bounds::BoundedMemory memory(0);
    Bands bands(24, maximum, &memory);
    std::pmr::vector<typename Layout::Storage> values(&memory);
    bool refused{};
    try {
        bands.initialize(values, layout);
    } catch (const rgn::query_detail::QueryFailure& f) {
        refused = f.status == rgn::PathStatus::budgetExceeded;
    }
    if (!refused || memory.peak || !values.empty())
        throw std::runtime_error("unsupported width allocated or silently truncated");
}
inline void memory() {
    std::size_t cases{};
    cases += memoryPair(Wide{}, Small{}, 32767);
    cases += memoryPair(Small{}, Byte{}, 127);
    unsupported(Byte{}, 128);
    unsupported(Small{}, 32768);
    if (cases != 112)
        throw std::runtime_error("certified width PMR campaign incomplete");
    std::cout << "certified_pmr_cases=" << cases << " unsupported_width_refusals=2\n";
}
inline void byteValues() {
    std::size_t values{}, orders{};
    for (Bound a = -127; a <= 127; ++a) {
        std::array<std::int8_t, 2> words{};
        const auto view = Byte{}.view(words, 2);
        view.set(0, 1, a);
        view.set(1, 0, -a);
        const auto readonly = Byte{}.readView(words, 2);
        static_assert(
            rgn::coordination_detail::ReservationDifferenceBoundsReadView<decltype(readonly)>);
        static_assert(
            !rgn::coordination_detail::ReservationDifferenceBoundsView<decltype(readonly)>);
        if (readonly.get(0, 1) != a || readonly.get(1, 0) != -a || readonly.get(0, 0)
            || readonly.get(1, 1))
            throw std::runtime_error("byte signed/read/diagonal identity changed");
        ++values;
        for (Bound b = -127; b <= 127; ++b) {
            const std::array<Bound, 2> wide{a, -a}, nextWide{b, -b};
            std::array<std::int8_t, 2> next{};
            const auto nextView = Byte{}.view(next, 2);
            nextView.set(0, 1, b);
            nextView.set(1, 0, -b);
            if ((wide <=> nextWide) != (words <=> next))
                throw std::runtime_error("negative byte order differs from int64");
            ++orders;
        }
    }
    if (values != 255 || orders != 65025)
        throw std::runtime_error("byte value campaign incomplete");
    std::cout << "byte_signed_values=" << values << " byte_signed_order_pairs=" << orders
              << " readonly_no_mutation=1\n";
}
inline void verify() {
    byteValues();
    numerical();
    memory();
    for (std::size_t count : {2U, 3U, 8U, 12U, 24U, 28U, 64U})
        for (std::uint32_t seed : {17U, 81U, 2209U, 9191U}) {
            differential(count, seed, 32767, Small{});
            differential(count, seed, 127, Byte{});
        }
    std::cout << "certified_width_insertions=5376\n";
}
} // namespace cbs_test::bounded_storage
