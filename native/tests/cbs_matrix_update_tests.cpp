#include <rgn/motion/control/cbs/difference_bounds/affected_edge_closure.h>
#include <rgn/motion/control/cbs/difference_bounds/bounded_int16.h>
#include <rgn/motion/control/cbs/difference_bounds/bounded_int8.h>
#include <rgn/motion/control/cbs/difference_bounds/bounds_contract.h>
#include <rgn/motion/control/cbs/difference_bounds/constraint_contract.h>
#include <rgn/motion/control/cbs/difference_bounds/dense.h>
#include <rgn/motion/control/cbs/difference_bounds/dense_edge_closure.h>
#include <rgn/motion/control/cbs/difference_bounds/seeded_propagation.h>
#include <rgn/motion/control/cbs/difference_bounds/zero_diagonal.h>
#include <rgn/motion/control/cbs/difference_constraint_admission.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_failure.h>
#include <rgn/test/cbs_matrix_update.h>

#include <algorithm>
#include <cstddef>
#include <iostream>
#include <limits>
#include <optional>
#include <stdexcept>
#include <vector>
using namespace rgn;
using namespace rgn::coordination_detail;
namespace {
using Bound = ReservationDifferenceBound;
struct Matrix {
    std::size_t count;
    std::vector<Bound> data;
    Bound get(std::size_t from, std::size_t to) const {
        return data[from * count + to];
    }
    void set(std::size_t from, std::size_t to, Bound value) {
        data[from * count + to] = value;
    }
    auto view() {
        return ReservationDenseDifferenceBoundsView(data, count);
    }
};
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
void close(Matrix& matrix) {
    for (std::size_t k = 0; k < matrix.count; ++k)
        for (std::size_t from = 0; from < matrix.count; ++from)
            for (std::size_t to = 0; to < matrix.count; ++to)
                matrix.set(from,
                           to,
                           std::max(matrix.get(from, to), matrix.get(from, k) + matrix.get(k, to)));
}
Matrix input(std::size_t count, std::size_t cap, std::size_t seed, Bound unit) {
    Matrix result{count, std::vector<Bound>(count * count, -static_cast<Bound>(cap) * unit)};
    for (std::size_t from = 0; from < count; ++from)
        for (std::size_t to = 0; to < count; ++to) {
            const auto a = (seed * 7 + from * 3 + from * from) % (cap + 1);
            const auto b = (seed * 7 + to * 3 + to * to) % (cap + 1);
            if (from == to)
                result.set(from, to, 0);
            else if ((from * 11 + to * 7 + seed) % 3 != 0)
                result.set(from,
                           to,
                           std::max(-static_cast<Bound>(cap) * unit,
                                    (static_cast<Bound>(b) - static_cast<Bound>(a)
                                     - static_cast<Bound>((from * 13 + to * 3 + seed) % 4))
                                        * unit));
        }
    close(result);
    return result;
}
// Independent whole schedules, filtering the original inequalities and newly
// inserted edge directly. No native closure/propagation generates this oracle.
bool advance(std::vector<std::size_t>& indices, std::size_t cap) {
    std::size_t actor{};
    while (actor < indices.size() && indices[actor] == cap) {
        indices[actor] = 0;
        ++actor;
    }
    if (actor == indices.size())
        return false;
    ++indices[actor];
    return true;
}
bool satisfies(const Matrix& parent,
               const std::vector<std::size_t>& ticks,
               std::optional<ReservationDifferenceEdge> edge) {
    for (std::size_t from = 0; from < parent.count; ++from)
        for (std::size_t to = 0; to < parent.count; ++to)
            if (static_cast<Bound>(ticks[to]) - static_cast<Bound>(ticks[from])
                < parent.get(from, to))
                return false;
    return !edge
           || static_cast<Bound>(ticks[edge->to]) - static_cast<Bound>(ticks[edge->from])
                  >= edge->gap;
}
void retainMinimum(std::optional<std::vector<std::size_t>>& least,
                   const std::vector<std::size_t>& ticks) {
    if (!least) {
        least = ticks;
        return;
    }
    for (std::size_t actor = 0; actor < ticks.size(); ++actor)
        (*least)[actor] = std::min((*least)[actor], ticks[actor]);
}
std::optional<std::vector<std::size_t>> oracle(const Matrix& parent,
                                               std::size_t cap,
                                               Bound unit,
                                               const std::vector<unsigned>& allowed,
                                               const std::vector<std::size_t>& initial,
                                               std::optional<ReservationDifferenceEdge> edge) {
    std::optional<std::vector<std::size_t>> least;
    std::vector<std::size_t> indices(parent.count), ticks(parent.count);
    do {
        bool valid = true;
        for (std::size_t actor = 0; actor < parent.count; ++actor) {
            ticks[actor] = indices[actor] * static_cast<std::size_t>(unit);
            valid = valid && (allowed[actor] & (1U << indices[actor]))
                    && ticks[actor] >= initial[actor];
        }
        if (valid && satisfies(parent, ticks, edge))
            retainMinimum(least, ticks);
    } while (advance(indices, cap));
    return least;
}
struct Unary {
    const std::vector<unsigned>& allowed;
    std::vector<std::size_t>& ticks;
    std::size_t cap, unit;
    std::size_t jumps{};
    bool raise(std::size_t actor, std::size_t minimum) {
        for (std::size_t index = 0; index <= cap; ++index)
            if ((allowed[actor] & (1U << index)) && index * unit >= minimum) {
                ticks[actor] = index * unit;
                jumps += ticks[actor] > minimum;
                return true;
            }
        return false;
    }
};
struct Counts {
    std::size_t closureChecks{}, affectedCells{}, denseCells{}, closurePrefixes{};
    std::size_t cases{}, jumps{}, seededWork{}, fullWork{}, refusals{}, prefixes{};
};
void refusalPrefixes(Matrix& closed,
                     ReservationPreparedDifferenceConstraint prepared,
                     const std::vector<unsigned>& allowed,
                     const std::vector<std::size_t>& initial,
                     std::size_t cap,
                     std::size_t unit,
                     std::size_t work,
                     Counts& counts) {
    if (counts.cases >= 32)
        return;
    for (std::size_t limit = 0; limit < work; ++limit) {
        auto ticks = initial;
        Unary unary{allowed, ticks, cap, unit};
        std::size_t admitted{};
        bool cancelled{};
        try {
            ReservationSeededClosedPropagation{}(
                closed.view(),
                closed.count,
                static_cast<Bound>(cap * unit),
                prepared,
                [&](std::size_t actor) { return ticks[actor]; },
                [&](std::size_t actor, std::size_t minimum) { return unary.raise(actor, minimum); },
                [&] {
                    if (admitted == limit)
                        throw query_detail::QueryFailure(PathStatus::cancelled);
                    ++admitted;
                });
        } catch (const query_detail::QueryFailure& error) {
            cancelled = error.status == PathStatus::cancelled;
        }
        require(cancelled && admitted == limit,
                "seeded cancellation was swallowed or exceeded its prefix");
        ++counts.prefixes;
    }
}
template <class View>
void install(View view, const Matrix& parent) {
    for (std::size_t first = 0; first < parent.count; ++first)
        for (std::size_t last = 0; last < parent.count; ++last)
            view.set(first, last, parent.get(first, last));
}
template <class View>
void closureCells(View view, const Matrix& dense, const Matrix& closed) {
    for (std::size_t first = 0; first < closed.count; ++first)
        for (std::size_t last = 0; last < closed.count; ++last)
            require(view.get(first, last) == closed.get(first, last)
                        && dense.get(first, last) == closed.get(first, last),
                    "affected closure changed a canonical matrix cell");
}
template <class View>
void closureRefusals(View view,
                     const Matrix& parent,
                     Bound maximum,
                     ReservationPreparedDifferenceConstraint prepared,
                     std::size_t work,
                     Counts& counts) {
    if (counts.closureChecks >= 48)
        return;
    for (std::size_t limit = 0; limit < work; ++limit) {
        install(view, parent);
        std::size_t admitted{};
        bool cancelled{};
        try {
            ReservationAffectedEdgeClosure{}(view, parent.count, maximum, prepared, [&] {
                if (admitted == limit)
                    throw query_detail::QueryFailure(PathStatus::cancelled);
                ++admitted;
            });
        } catch (const query_detail::QueryFailure& error) {
            cancelled = error.status == PathStatus::cancelled;
        }
        require(cancelled && admitted == limit,
                "affected closure swallowed/exceeded a control refusal");
        ++counts.closurePrefixes;
    }
}
template <class Layout>
void closure(const Layout& layout,
             const Matrix& parent,
             const Matrix& closed,
             ReservationPreparedDifferenceConstraint prepared,
             Bound maximum,
             Counts& counts) {
    const auto extent = layout.extent(parent.count);
    if (!extent)
        throw std::runtime_error("fixture extent was not admitted");
    std::pmr::vector<typename Layout::Storage> values(extent.value());
    const auto view = layout.view(values, parent.count);
    install(view, parent);
    std::size_t work{};
    const auto actual =
        ReservationAffectedEdgeClosure{}(view, parent.count, maximum, prepared, [&] { ++work; });
    auto dense = parent;
    std::size_t denseWork{};
    const auto reference = ReservationDenseEdgeClosure{}(
        dense.view(), dense.count, maximum, prepared, [&] { ++denseWork; });
    const auto expected =
        std::ranges::none_of(closed.data, [&](Bound value) { return value > maximum; });
    require(actual == reference && actual == expected,
            "affected closure differs from independent Floyd result");
    if (actual)
        closureCells(view, dense, closed);
    closureRefusals(view, parent, maximum, prepared, work, counts);
    counts.affectedCells += work;
    counts.denseCells += denseWork;
    ++counts.closureChecks;
}
void closureLayouts(const Matrix& parent,
                    const Matrix& closed,
                    ReservationPreparedDifferenceConstraint prepared,
                    Bound maximum,
                    Counts& counts) {
    closure(ReservationDenseDifferenceBoundsLayout{}, parent, closed, prepared, maximum, counts);
    closure(
        ReservationZeroDiagonalDifferenceBoundsLayout{}, parent, closed, prepared, maximum, counts);
    if (maximum <= 127)
        closure(ReservationBoundedInt8DifferenceBoundsLayout{},
                parent,
                closed,
                prepared,
                maximum,
                counts);
    if (maximum <= 32767)
        closure(ReservationBoundedInt16DifferenceBoundsLayout{},
                parent,
                closed,
                prepared,
                maximum,
                counts);
}
void edgeCase(const Matrix& parent,
              std::size_t cap,
              Bound unit,
              const std::vector<unsigned>& allowed,
              const std::vector<std::size_t>& initial,
              ReservationDifferenceEdge edge,
              Counts& counts) {
    auto closed = parent;
    const auto prepared = CbsDefaultDifferenceConstraintAdmission{}(
        closed.view(), edge, static_cast<Bound>(cap) * unit);
    const auto expected = oracle(parent, cap, unit, allowed, initial, edge);
    if (prepared.status == ReservationDifferenceConstraintStatus::contradiction) {
        require(!expected, "admitted contradiction has an independent feasible schedule");
        return;
    }
    closed.set(edge.from, edge.to, std::max(closed.get(edge.from, edge.to), edge.gap));
    close(closed);
    closureLayouts(parent, closed, prepared, static_cast<Bound>(cap) * unit, counts);
    if (std::ranges::any_of(closed.data,
                            [&](Bound value) { return value > static_cast<Bound>(cap) * unit; })) {
        require(!expected, "closure cap refusal has an independent feasible schedule");
        return;
    }
    auto ticks = initial, full = initial;
    Unary unary{allowed, ticks, cap, static_cast<std::size_t>(unit)};
    Unary fullUnary{allowed, full, cap, static_cast<std::size_t>(unit)};
    std::size_t work{}, fullWork{};
    const auto result = ReservationSeededClosedPropagation{}(
        closed.view(),
        closed.count,
        static_cast<Bound>(cap) * unit,
        prepared,
        [&](std::size_t actor) { return ticks[actor]; },
        [&](std::size_t actor, std::size_t minimum) { return unary.raise(actor, minimum); },
        [&] { ++work; });
    const auto reference = ReservationClosedDeparturePropagation{}(
        closed.view(),
        closed.count,
        static_cast<Bound>(cap) * unit,
        [&](std::size_t actor) { return full[actor]; },
        [&](std::size_t actor, std::size_t minimum) { return fullUnary.raise(actor, minimum); },
        [&] { ++fullWork; });
    require(result == expected.has_value() && reference == result,
            "seeded/full result differs from exhaustive feasibility");
    require(!result || (ticks == *expected && full == ticks),
            "seeded envelope differs from independent least schedule");
    counts.jumps += unary.jumps;
    counts.seededWork += work;
    counts.fullWork += fullWork;
    counts.refusals += !result;
    refusalPrefixes(
        closed, prepared, allowed, initial, cap, static_cast<std::size_t>(unit), work, counts);
    ++counts.cases;
}
void finiteEdges(const Matrix& parent,
                 std::size_t cap,
                 Bound unit,
                 const std::vector<unsigned>& allowed,
                 const std::vector<std::size_t>& initial,
                 Counts& counts) {
    for (std::size_t from = 0; from < parent.count; ++from)
        for (std::size_t to = 0; to < parent.count; ++to) {
            if (from == to)
                continue;
            for (Bound gap = -static_cast<Bound>(cap); gap <= static_cast<Bound>(cap); ++gap)
                edgeCase(parent, cap, unit, allowed, initial, {from, to, gap * unit}, counts);
        }
}
void finiteSample(std::size_t count,
                  std::size_t cap,
                  std::size_t seed,
                  unsigned pattern,
                  Bound unit,
                  Counts& counts) {
    const auto parent = input(count, cap, seed, unit);
    std::vector<unsigned> allowed(count);
    for (std::size_t actor = 0; actor < count; ++actor)
        allowed[actor] = pattern == 0
                             ? (1U << (cap + 1)) - 1
                             : static_cast<unsigned>(
                                   (seed * 7 + actor * 13 + static_cast<std::size_t>(pattern) * 11)
                                   % (1U << (cap + 1)))
                                   | 1U;
    const auto initial =
        oracle(parent, cap, unit, allowed, std::vector<std::size_t>(count), std::nullopt);
    if (initial)
        finiteEdges(parent, cap, unit, allowed, *initial, counts);
}
void finitePatterns(std::size_t count, std::size_t cap, Counts& counts) {
    for (std::size_t seed = 0; seed < 16; ++seed)
        for (unsigned pattern = 0; pattern < 4; ++pattern)
            for (Bound unit : {1, 3})
                finiteSample(count, cap, seed, pattern, unit, counts);
}
void finite() {
    Counts counts;
    for (std::size_t count : {2U, 3U, 4U})
        for (std::size_t cap : {2U, 4U})
            finitePatterns(count, cap, counts);
    require(counts.closureChecks && counts.closurePrefixes, "closure campaign missed coverage");
    std::cout << "closure_checks=" << counts.closureChecks
              << " affected_cells=" << counts.affectedCells << " dense_cells=" << counts.denseCells
              << " cancellation_prefixes=" << counts.closurePrefixes << '\n';
    require(counts.jumps && counts.refusals && counts.prefixes,
            "finite campaign missed jump/refusal/control cases");
    std::cout << "independent_envelopes=" << counts.cases << " unary_jumps=" << counts.jumps
              << " unary_refusals=" << counts.refusals
              << " cancellation_prefixes=" << counts.prefixes
              << " work_seeded=" << counts.seededWork << " work_full=" << counts.fullWork << '\n';
}
void width() {
    for (std::size_t count : {1U, 63U, 64U, 65U, 128U}) {
        const std::size_t cap = 8;
        auto parent = input(count, cap, 0, 1);
        // Uncoupled box input, then one admitted edge; both bitmap boundary and
        // fallback are checked with the same closed matrix and unary contract.
        std::fill(parent.data.begin(), parent.data.end(), -static_cast<Bound>(cap));
        for (std::size_t actor = 0; actor < count; ++actor)
            parent.set(actor, actor, 0);
        const ReservationDifferenceEdge edge{0, count - 1, count == 1 ? 0 : 1};
        const auto original = parent;
        const auto prepared = CbsDefaultDifferenceConstraintAdmission{}(parent.view(), edge, cap);
        parent.set(edge.from, edge.to, edge.gap);
        close(parent);
        Counts widths;
        closureLayouts(original, parent, prepared, cap, widths);
        require(count <= 64 || widths.affectedCells == widths.denseCells,
                "closure width did not fall back exactly");
        std::vector<std::size_t> ticks(count), full(count);
        std::size_t work{}, fullWork{};
        const auto result = ReservationSeededClosedPropagation{}(
            parent.view(),
            count,
            cap,
            prepared,
            [&](std::size_t i) { return ticks[i]; },
            [&](std::size_t i, std::size_t t) {
                ticks[i] = t;
                return true;
            },
            [&] { ++work; });
        const auto reference = ReservationClosedDeparturePropagation{}(
            parent.view(),
            count,
            cap,
            [&](std::size_t i) { return full[i]; },
            [&](std::size_t i, std::size_t t) {
                full[i] = t;
                return true;
            },
            [&] { ++fullWork; });
        require(result && reference && ticks == full,
                "word boundary/fallback differs from complete propagation");
        require(count <= 64 || work == fullWork,
                "unsupported width did not use the exact complete fallback");
        std::cout << "count=" << count << " work_seeded=" << work << " work_full=" << fullWork
                  << " fallback=" << (count > 64) << '\n';
    }
}
void numeric() {
    for (const Bound maximum :
         {Bound{0}, Bound{1}, Bound{127}, Bound{32767}, std::numeric_limits<Bound>::max() / 4}) {
        Matrix parent{3, std::vector<Bound>(9, -maximum)};
        for (std::size_t actor = 0; actor < 3; ++actor)
            parent.set(actor, actor, 0);
        const ReservationDifferenceEdge edge{0, 2, maximum};
        const auto prepared =
            CbsDefaultDifferenceConstraintAdmission{}(parent.view(), edge, maximum);
        auto closed = parent;
        closed.set(edge.from, edge.to, edge.gap);
        close(closed);
        Counts counts;
        closureLayouts(parent, closed, prepared, maximum, counts);
        std::vector<std::size_t> ticks(3), full(3);
        std::size_t work{}, fullWork{};
        const auto result = ReservationSeededClosedPropagation{}(
            closed.view(),
            3,
            maximum,
            prepared,
            [&](std::size_t actor) { return ticks[actor]; },
            [&](std::size_t actor, std::size_t minimum) {
                ticks[actor] = minimum;
                return true;
            },
            [&] { ++work; });
        const auto reference = ReservationClosedDeparturePropagation{}(
            closed.view(),
            3,
            maximum,
            [&](std::size_t actor) { return full[actor]; },
            [&](std::size_t actor, std::size_t minimum) {
                full[actor] = minimum;
                return true;
            },
            [&] { ++fullWork; });
        require(result && reference && ticks == full
                    && ticks[2] == static_cast<std::size_t>(maximum),
                "numeric extreme lost exact closure/departure");
    }
    std::cout << "numeric_extremes=5 passed\n";
}
} // namespace

void rgn::test::cbsMatrixUpdateContracts() {
    finite();
    width();
    numeric();
}
