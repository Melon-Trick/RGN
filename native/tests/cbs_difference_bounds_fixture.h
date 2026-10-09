#pragma once
#include <rgn/motion/control/cbs/difference_bounds/zero_diagonal.h>
#include <rgn/motion/control/cbs/relative_bands/delay_bands.h>

#include <array>
#include <compare>
#include <iostream>
#include <limits>
#include <memory_resource>
#include <stdexcept>
#include <vector>

namespace cbs_test::difference_bounds {
using Bound = rgn::coordination_detail::ReservationDifferenceBound;
using Bands = rgn::coordination_detail::ReservationDelayBands;
using Dense = rgn::coordination_detail::ReservationDenseDifferenceBoundsView;
using Layout = rgn::coordination_detail::ReservationZeroDiagonalDifferenceBoundsLayout;
using Values = std::pmr::vector<Bound>;

template <class Storage>
std::size_t admittedExtent(const Storage& layout, std::size_t count) {
    const auto extent = layout.extent(count);
    if (!extent)
        throw std::runtime_error("difference matrix test extent not admitted");
    return *extent;
}

template <class View>
void verifyLogical(const Values& dense, const View& compact, std::size_t count) {
    for (std::size_t from = 0; from < count; ++from)
        for (std::size_t to = 0; to < count; ++to)
            if (dense[from * count + to] != compact.get(from, to))
                throw std::runtime_error("difference view lost an int64 logical matrix value");
}

inline bool compareStep(const Bands& bands,
                        Values& dense,
                        Values& packed,
                        std::size_t count,
                        const Bands::Band& band,
                        bool lower,
                        std::size_t& work) {
    std::size_t packedWork{};
    const bool accepted = bands.constrain(dense, band, lower, [&] { ++work; });
    const auto view = Layout{}.view(packed, count);
    const bool compactAccepted = bands.constrain(view, band, lower, [&] { ++packedWork; });
    if (accepted != compactAccepted || work != packedWork)
        throw std::runtime_error("matrix views changed closure refusal or work admission");
    verifyLogical(dense, view, count);
    return accepted;
}

inline void verifyOrder(const Values& dense,
                        const Values& parentDense,
                        const Values& packed,
                        const Values& parentPacked) {
    if ((dense <=> parentDense) != (packed <=> parentPacked))
        throw std::runtime_error("omitting canonical diagonal zeros changed state ordering");
}

inline void
verifyPropagation(const Bands& bands, Values& dense, Values& packed, std::size_t count) {
    std::vector<std::size_t> first(count), second(count);
    std::size_t firstWork{}, secondWork{};
    const auto raiseFirst = [&](std::size_t agent, std::size_t value) {
        first[agent] = value;
        return true;
    };
    const auto raiseSecond = [&](std::size_t agent, std::size_t value) {
        second[agent] = value;
        return true;
    };
    const bool a = bands.propagate(
        dense, [&](std::size_t i) { return first[i]; }, raiseFirst, [&] { ++firstWork; });
    const bool b = bands.propagate(
        Layout{}.view(packed, count),
        [&](std::size_t i) { return second[i]; },
        raiseSecond,
        [&] { ++secondWork; });
    if (a != b || first != second || firstWork != secondWork)
        throw std::runtime_error("matrix views changed finite propagation or its charges");
}

template <class View>
std::pair<std::size_t, bool> refusedPrefix(const Bands& bands,
                                           View view,
                                           const Bands::Band& band,
                                           bool lower,
                                           std::size_t limit,
                                           rgn::PathStatus status) {
    std::size_t attempted{};
    bool refused{};
    try {
        bands.constrain(view, band, lower, [&] {
            if (++attempted > limit)
                throw rgn::query_detail::QueryFailure(status);
        });
    } catch (const rgn::query_detail::QueryFailure& failure) {
        if (failure.status != status)
            throw;
        refused = true;
    }
    return {attempted, refused};
}

inline void verifyPrefix(const Bands& bands,
                         const Values& dense,
                         const Values& packed,
                         std::size_t count,
                         const Bands::Band& band,
                         bool lower,
                         std::size_t limit,
                         rgn::PathStatus status) {
    auto first = dense, second = packed;
    const auto a = refusedPrefix(bands, Dense(first, count), band, lower, limit, status);
    const auto view = Layout{}.view(second, count);
    const auto b = refusedPrefix(bands, view, band, lower, limit, status);
    if (a != b)
        throw std::runtime_error("matrix views changed the paid execution refusal prefix");
    verifyLogical(first, view, count);
}

inline void verifyNumericCase(const Bands& bands,
                              const Values& dense,
                              const Values& packed,
                              std::size_t count,
                              Bound gap,
                              bool lower) {
    const Bands::Band band = lower ? Bands::Band{0, count - 1, 1 - gap, 1 - gap}
                                   : Bands::Band{count - 1, 0, gap - 1, gap - 1};
    auto first = dense, second = packed;
    std::size_t work{};
    if (compareStep(bands, first, second, count, band, lower, work))
        verifyPropagation(bands, first, second, count);
    for (std::size_t limit : {0U, 1U, 3U, 7U})
        for (auto status : {rgn::PathStatus::budgetExceeded, rgn::PathStatus::cancelled})
            verifyPrefix(bands, dense, packed, count, band, lower, limit, status);
}

inline void verifyNumeric() {
    auto* memory = std::pmr::new_delete_resource();
    std::size_t cases{};
    for (std::size_t count : {2U, 3U, 8U})
        for (std::size_t cap : {std::size_t{7},
                                std::size_t{2147483647} / 4,
                                std::size_t(std::numeric_limits<Bound>::max() / 4)}) {
            Bands bands(count, cap, memory);
            Values dense(memory), packed(memory);
            bands.initialize(dense);
            bands.initialize(packed, Layout{});
            const auto maximum = static_cast<Bound>(cap);
            for (Bound gap :
                 {-maximum, -maximum + 1, Bound{0}, Bound{1}, maximum - 1, maximum, maximum + 1})
                for (bool lower : {false, true}) {
                    verifyNumericCase(bands, dense, packed, count, gap, lower);
                    ++cases;
                }
        }
    if (cases != 126)
        throw std::runtime_error("difference view numeric matrix incomplete");
    std::cout << "wide_numeric_cases=" << cases << " refusal_prefixes=" << cases * 8 << '\n';
}

class BoundedMemory final : public std::pmr::memory_resource {
public:
    explicit BoundedMemory(std::size_t limit) : limit_(limit) {}
    std::size_t peak{};
    std::size_t liveBytes() const {
        return used_;
    }

private:
    void* do_allocate(std::size_t bytes, std::size_t alignment) override {
        if (bytes > limit_ - used_)
            throw std::bad_alloc();
        auto* result = std::pmr::new_delete_resource()->allocate(bytes, alignment);
        used_ += bytes;
        peak = std::max(peak, used_);
        return result;
    }
    void do_deallocate(void* value, std::size_t bytes, std::size_t alignment) override {
        used_ -= bytes;
        std::pmr::new_delete_resource()->deallocate(value, bytes, alignment);
    }
    bool do_is_equal(const memory_resource& other) const noexcept override {
        return this == &other;
    }
    std::size_t limit_, used_{};
};

template <class Storage>
void verifyAdmission(std::size_t count,
                     std::size_t bytes,
                     std::size_t expected,
                     const Storage& layout) {
    BoundedMemory memory(bytes);
    Bands bands(count, 128, &memory);
    Values values(&memory);
    bool refused{};
    try {
        bands.initialize(values, layout);
    } catch (const std::bad_alloc&) {
        refused = true;
    }
    if (refused != (expected > bytes) || memory.peak != (refused ? 0 : expected))
        throw std::runtime_error("difference matrix PMR admission lost its actual byte limit");
}

inline void verifyMemory() {
    const rgn::coordination_detail::ReservationDenseDifferenceBoundsLayout dense;
    const Layout compact;
    std::size_t cases{};
    for (std::size_t count : {1U, 2U, 3U, 8U, 12U, 24U, 64U}) {
        const auto before = admittedExtent(dense, count) * sizeof(Bound);
        const auto after = admittedExtent(compact, count) * sizeof(Bound);
        if (before - after != count * sizeof(Bound))
            throw std::runtime_error("difference view removed more than canonical diagonal zeros");
        for (std::size_t bytes :
             std::array<std::size_t, 4>{after ? after - 1 : 0, after, before - 1, before}) {
            verifyAdmission(count, bytes, before, dense);
            verifyAdmission(count, bytes, after, compact);
            cases += 2;
        }
        std::cout << "matrix_count=" << count << " dense_bytes=" << before
                  << " compact_bytes=" << after << '\n';
    }
    if (cases != 56)
        throw std::runtime_error("difference matrix admission matrix incomplete");
    std::cout << "matrix_pmr_cases=" << cases << '\n';
}

inline void verifyShape() {
    const rgn::coordination_detail::ReservationDenseDifferenceBoundsLayout dense;
    const Layout compact;
    for (std::size_t count :
         {std::numeric_limits<std::size_t>::max(), std::numeric_limits<std::size_t>::max() / 2})
        if (dense.extent(count) || compact.extent(count))
            throw std::runtime_error("difference matrix extent overflow admitted");
    Values values(admittedExtent(compact, 3), 0, std::pmr::new_delete_resource());
    const auto view = compact.view(values, 3);
    view.set(0, 2, std::numeric_limits<Bound>::min());
    view.set(1, 0, std::numeric_limits<Bound>::max());
    if (view.get(0, 2) != std::numeric_limits<Bound>::min()
        || view.get(1, 0) != std::numeric_limits<Bound>::max() || view.get(1, 1) != 0)
        throw std::runtime_error("difference storage narrowed int64 or changed a canonical zero");
}

inline void verify() {
    verifyNumeric();
    verifyMemory();
    verifyShape();
}
} // namespace cbs_test::difference_bounds
