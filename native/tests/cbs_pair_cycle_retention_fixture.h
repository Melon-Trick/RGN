#pragma once
#include <rgn/framework/memory/member_word_view.h>
#include <rgn/motion/control/cbs/coupling_bounds/pair_cycle_hint.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <span>

#include "cbs_integral_clique_oracle_fixture.h"
namespace cbs_test::pair_cycle_retention {
using namespace rgn::coordination_detail;
using integral_clique::require;
struct Cell {
    std::uint64_t sentinel{0xa5a5a5a5a5a5a5a5};
    std::uint32_t word{};
};
struct Source {
    std::span<Cell> cells;
    auto operator()() const noexcept {
        return rgn::foundation_detail::MemberWordView<Cell, &Cell::word>{cells};
    }
};
template <std::size_t Prefix = CbsPairCycleWordLayout::graphWords>
struct AcceptKnown {
    static constexpr std::size_t requiredWords = CbsPairCycleWordLayout::graphWords;
    auto admitted(const Source& source) const noexcept {
        return source().prefix(Prefix);
    }
    template <class View>
    void record(const Source&, const View&, CbsRoutePairQuery) const noexcept {}
    template <class View>
    bool known(const Source&, const View&, CbsRoutePairQuery) const noexcept {
        return true;
    }
};
using AllKnown = AcceptKnown<>;
struct Selective : AllKnown {
    template <class View>
    bool known(const Source&, const View&, CbsRoutePairQuery q) const noexcept {
        return q.firstRoutes == 1 && q.secondRoutes == 1;
    }
};
struct Stateful : AllKnown {
    bool state{};
};
struct Missing {};
struct ShortLayout : AllKnown {
    static constexpr std::size_t requiredWords = 127;
};
struct Throwing : AllKnown {
    template <class View>
    bool known(const Source&, const View&, CbsRoutePairQuery) const {
        return false;
    }
};
using InvalidPrefix = AcceptKnown<127>;
struct ThrowingConstructor : AllKnown {
    ThrowingConstructor() noexcept(false);
};
static_assert(CbsPairCycleIdentityRetention<AllKnown, Source>);
static_assert(CbsPairCycleIdentityRetention<Selective, Source>);
static_assert(!CbsPairCycleIdentityRetention<Stateful, Source>);
static_assert(!CbsPairCycleIdentityRetention<Missing, Source>);
static_assert(!CbsPairCycleIdentityRetention<ShortLayout, Source>);
static_assert(!CbsPairCycleIdentityRetention<Throwing, Source>);
static_assert(!CbsPairCycleIdentityRetention<ThrowingConstructor, Source>);

struct Model {
    std::array<std::array<bool, 64>, 64> adjacency{};
    void record(std::size_t a, std::size_t b) {
        adjacency[a][b] = true;
        adjacency[b][a] = true;
    }
    std::uint64_t candidates(std::size_t a, std::size_t b, bool selective) const {
        std::uint64_t result{};
        for (std::size_t c = 0; c < 64; ++c) {
            const bool current = !selective || ((a + c) % 2 == 0 && (b + c) % 2 == 0);
            if (adjacency[a][c] && adjacency[b][c] && current)
                result |= std::uint64_t{1} << c;
        }
        return result;
    }
};
template <class Hint>
inline void refusedQueries(Hint& hint, const std::array<Cell, 130>& cells) {
    const auto before = cells;
    const auto query = [](std::size_t a, std::size_t b) noexcept -> CbsRoutePairQuery {
        return {a, b, 1, 1, 0, 0};
    };
    for (auto pair : std::array<CbsRoutePairQuery, 3>{
             {{64, 1, 1, 1, 0, 0}, {1, 64, 1, 1, 0, 0}, {1, 1, 1, 1, 0, 0}}}) {
        hint.record(pair);
        require(!hint.possible(pair) && !hint.candidates(pair, query),
                "unsupported graph query indexed");
    }
    for (std::size_t i = 0; i < cells.size(); ++i)
        require(cells[i].word == before[i].word, "unsupported graph record changed metadata");
}

template <class Retention>
inline std::size_t substitution(bool selective) {
    std::array<Cell, 130> cells;
    CbsPairCycleHint<Source, Retention> hint(Source{std::span<Cell>(cells).subspan(1, 128)});
    static_assert(CbsTriangleProbeHint<decltype(hint)>);
    Model model;
    const auto query = [](std::size_t a, std::size_t b) noexcept -> CbsRoutePairQuery {
        const std::uint64_t mask = (a + b) % 2 ? 3 : 1;
        return {a, b, mask, mask, 0, 0};
    };
    std::size_t checked{};
    for (std::size_t step = 0; step < 256; ++step) {
        const auto a = (step * 17) % 64, b = (a + 1 + step / 64) % 64;
        hint.record(query(a, b));
        model.record(a, b);
        for (std::size_t other = 0; other < 64; ++other)
            if (other != a) {
                require(hint.candidates(query(a, other), query)
                            == model.candidates(a, other, selective),
                        "substituted cycle retention changed current candidate coverage");
                require(hint.candidates(query(a, other)) == model.candidates(a, other, false),
                        "identity retention changed the shared historical graph");
                ++checked;
            }
    }
    refusedQueries(hint, cells);
    for (const auto& cell : cells)
        require(cell.sentinel == 0xa5a5a5a5a5a5a5a5, "graph touched nonword fields");
    require(cells.front().word == 0 && cells.back().word == 0, "graph crossed the admitted prefix");
    return checked;
}
inline void invalidPrefix() {
    std::array<Cell, 130> cells;
    CbsPairCycleHint<Source, InvalidPrefix> hint(Source{std::span<Cell>(cells).subspan(1, 128)});
    hint.record({0, 1, 1, 1, 0, 0});
    require(!hint.possible({0, 1, 1, 1, 0, 0}), "short strategy prefix published adjacency");
    for (const auto& cell : cells)
        require(cell.word == 0, "short strategy prefix was accessed");
}
inline void verify() {
    const auto all = substitution<AllKnown>(false), selective = substitution<Selective>(true);
    invalidPrefix();
    require(all == 16128 && selective == all, "cycle retention substitution coverage lost");
    std::cout << "cycle_retention_substitutions=" << all + selective
              << " structural_refusals=5 short_result_refusals=1\n";
}
} // namespace cbs_test::pair_cycle_retention
