#pragma once
#include <rgn/framework/memory/member_word_view.h>
#include <rgn/motion/control/cbs/pairs/pair_estimate_slots.h>
#include <rgn/motion/control/cbs/pairs/pair_history_storage.h>
#include <rgn/motion/control/cbs/pairs/pair_query_identity.h>
#include <rgn/motion/control/cbs/coupling_bounds/admitted_pair_history_extent.h>
#include <rgn/motion/control/cbs/coupling_bounds/fixed_pair_history_extent.h>
#include <rgn/motion/control/cbs/coupling_bounds/retained_pair_cycle_hint.h>
#include <rgn/motion/control/cbs/pairs/estimate_contract.h>
#include <rgn/motion/control/cbs/coupling_bounds/triangle_hint_contract.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <limits>
#include <map>
#include <span>
#include <stdexcept>
#include <vector>

#include "cbs_difference_bounds_fixture.h"
#include "cbs_integral_clique_oracle_fixture.h"
namespace cbs_test::admitted_pair_history {
using integral_clique::require;
using namespace rgn::coordination_detail;
struct Cell {
    std::uint64_t sentinel{0xa5a5a5a5a5a5a5a5};
    std::uint32_t word{};
};
inline CbsPairEstimateKey identity(CbsRoutePairQuery q) {
    return {q.a, q.b, q.firstRoutes, q.secondRoutes, q.firstTick, q.secondTick};
}
struct Model {
    std::array<std::array<bool, 64>, 64> edges{};
    std::map<std::size_t, CbsPairEstimateKey> recent;
    std::size_t records{};
    void record(CbsRoutePairQuery q) {
        if (q.a == q.b || q.a >= 64 || q.b >= 64)
            return;
        edges[q.a][q.b] = true;
        edges[q.b][q.a] = true;
        const auto k = identity(q);
        recent[CbsPairQueryIdentity::slot(k) % records] = k;
    }
    bool known(CbsRoutePairQuery q) const {
        const auto k = identity(q);
        const auto found = recent.find(CbsPairQueryIdentity::slot(k) % records);
        return found != recent.end() && found->second == k;
    }
    template <class Query>
    std::uint64_t candidates(std::size_t a, std::size_t b, const Query& query) const {
        if (a == b || a >= 64 || b >= 64)
            return 0;
        std::uint64_t result{};
        for (std::size_t c = 0; c < 64; ++c)
            if (edges[a][c] && edges[b][c] && known(query(std::min(a, c), std::max(a, c)))
                && known(query(std::min(b, c), std::max(b, c))))
                result |= std::uint64_t{1} << c;
        return result;
    }
};
template <class Hint>
std::size_t refusedQueries(Hint& hint, const std::vector<Cell>& cells) {
    std::size_t checks{};
    const auto zero = [](std::size_t a, std::size_t b) noexcept -> CbsRoutePairQuery {
        return {a, b, 0, 0, 0, 0};
    };
    for (auto q : std::array<CbsRoutePairQuery, 4>{
             {{64, 1, 0, 0, 0, 0},
              {1, 64, 0, 0, 0, 0},
              {1, 1, 0, 0, 0, 0},
              {std::numeric_limits<std::size_t>::max(), 1, 0, 0, 0, 0}}}) {
        std::vector<std::uint32_t> before;
        before.reserve(cells.size());
        for (const auto& cell : cells)
            before.push_back(cell.word);
        hint.record(q);
        require(!hint.possible(q) && hint.candidates(q, zero) == 0, "unsupported history indexed");
        for (std::size_t i = 0; i < cells.size(); ++i)
            require(before[i] == cells[i].word, "unsupported record changed cells");
        ++checks;
    }
    return checks;
}
inline void
preservedCells(const std::vector<Cell>& cells, std::size_t capacity, std::size_t records) {
    for (const auto& cell : cells)
        require(cell.sentinel == 0xa5a5a5a5a5a5a5a5, "history changed nonword fields");
    require(cells.front().word == 0 && cells.back().word == 0, "history crossed admitted prefix");
    for (std::size_t i = (records ? 128 + records * 13 : 0) + 1; i <= capacity; ++i)
        require(cells[i].word == 0, "history exceeded its prefix");
}

template <class Policy>
std::size_t substitution(std::size_t capacity) {
    std::vector<Cell> cells(capacity + 2);
    const auto source = [&]() noexcept {
        return rgn::foundation_detail::MemberWordView<Cell, &Cell::word>{
            std::span<Cell>(cells).subspan(1, capacity)};
    };
    CbsWordPairCycleHint<decltype(source), Policy> hint(source);
    static_assert(CbsTriangleProbeHint<decltype(hint)>);
    static_assert(sizeof(hint) == sizeof(source));
    require(decltype(hint)::requiredWords == 128 + 13 * Policy::minimumRecords,
            "history footprint changed");
    Model model;
    model.records = Policy{}(capacity, 128, 13);
    std::size_t checks{};
    for (std::size_t round = 0; round < 512; ++round) {
        const auto query = [&](std::size_t a, std::size_t b) noexcept -> CbsRoutePairQuery {
            const auto phase = round / 7;
            return {a,
                    b,
                    (std::uint64_t{1} << 63) | phase,
                    ~std::uint64_t{phase},
                    phase ^ (std::uint64_t{1} << 63),
                    ~std::uint64_t{phase + 1}};
        };
        const auto a = (round * 17) % 64, b = (round * 31 + 1) % 64, c = (round * 7 + 2) % 64;
        for (const auto q :
             std::array<CbsRoutePairQuery, 3>{query(std::min(a, b), std::max(a, b)),
                                              query(std::min(a, c), std::max(a, c)),
                                              query(std::min(b, c), std::max(b, c))}) {
            hint.record(q);
            if (model.records)
                model.record(q);
        }
        for (std::size_t first = 0; first < 64; first += 7)
            for (std::size_t second = 0; second < 64; second += 11) {
                require(hint.candidates(query(first, second), query)
                            == model.candidates(first, second, query),
                        "history identity or collision mismatch");
                ++checks;
            }
    }
    checks += refusedQueries(hint, cells);
    preservedCells(cells, capacity, model.records);
    return checks;
}
template <class Slots>
void cache() {
    cbs_test::difference_bounds::BoundedMemory memory(Slots::entryBytes * 2048);
    {
        Slots slots(&memory);
        const CbsWordPairHistoryFactory factory;
        static_assert(CbsPairHistoryFactory<decltype(factory), Slots>);
        auto hint = factory(slots);
        const CbsRoutePairQuery edge{0, 1, 3, 7, 0, 0};
        hint.record(edge);
        require(memory.peak == 0 && slots.metadataWords().size() == 0,
                "history admitted independent pool");
        std::size_t paid{};
        const auto expand = [&] { ++paid; };
        static_cast<void>(
            slots.lookup(identity(edge), CbsPairEstimateKind::route, 0, 2048, expand));
        for (std::size_t i = 2; i < 64; ++i) {
            hint.record({0, i, 3, 7, 0, 0});
            hint.record({1, i, 3, 7, 0, 0});
        }
        require(hint.possible(edge) && paid == 1 && memory.peak == Slots::entryBytes * 2048,
                "history paid costs or added scratch");
        slots.remember(identity(edge), CbsPairEstimateKind::route, 0, {7., true});
        require(hint.possible(edge) && paid == 1, "certificate destroyed graph or read cache");
    }
    require(memory.liveBytes() == 0, "history extended cache lifetime");
}
inline void verify() {
    std::size_t checks{};
    for (std::size_t cap : {0U, 959U, 960U, 961U, 2048U})
        checks += substitution<CbsFixedPairHistoryExtent>(cap);
    for (std::size_t cap : {0U, 127U, 140U, 141U, 142U, 959U, 960U, 961U, 1791U, 1792U, 2048U})
        checks += substitution<CbsAdmittedPairHistoryExtent>(cap);
    require(CbsAdmittedPairHistoryExtent{}(std::numeric_limits<std::size_t>::max(), 128, 13)
                == (std::numeric_limits<std::size_t>::max() - 128) / 13,
            "full-width extent overflow");
    require(!CbsAdmittedPairHistoryExtent{}(128, 128, 0), "zero record admitted");
    cache<CbsPairEstimateSlots>();
    cache<CbsPackedActorPairEstimateSlots>();
    std::cout << "history_checks=" << checks
              << " fixed_capacities=5 admitted_capacities=11 fullwidth=2 cache_backends=2 "
                 "extra_pool_bytes=0\n";
}
} // namespace cbs_test::admitted_pair_history
