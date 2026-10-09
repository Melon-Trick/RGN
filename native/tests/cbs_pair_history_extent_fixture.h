#pragma once
#include <rgn/framework/memory/member_word_view.h>
#include <rgn/motion/control/cbs/coupling_bounds/retained_pair_cycle_hint.h>
#include <rgn/motion/control/cbs/pairs/estimate_contract.h>
#include <rgn/motion/control/cbs/coupling_bounds/history_extent_contract.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <span>

#include "cbs_integral_clique_oracle_fixture.h"
namespace cbs_test::pair_history_extent {
using namespace rgn::coordination_detail;
struct MissingMinimum {
    std::size_t operator()(std::size_t, std::size_t, std::size_t) const noexcept {
        return 1;
    }
};
struct FloatingMinimum : MissingMinimum {
    static constexpr double minimumRecords = 1;
};
struct ZeroMinimum : MissingMinimum {
    static constexpr std::size_t minimumRecords = 0;
};
struct NonconstantMinimum : MissingMinimum {
    static const std::size_t minimumRecords;
};
struct ThrowingConstructor : MissingMinimum {
    static constexpr std::size_t minimumRecords = 1;
    ThrowingConstructor() noexcept(false);
};
static_assert(!CbsPairHistoryExtent<MissingMinimum>);
static_assert(!CbsPairHistoryExtent<FloatingMinimum>);
static_assert(!CbsPairHistoryExtent<ZeroMinimum>);
static_assert(!CbsPairHistoryExtent<NonconstantMinimum>);
static_assert(!CbsPairHistoryExtent<ThrowingConstructor>);
template <std::size_t Count>
struct InvalidResult {
    static constexpr std::size_t minimumRecords = 2;
    std::size_t operator()(std::size_t, std::size_t, std::size_t) const noexcept {
        return Count;
    }
};
struct Cell {
    std::uint64_t sentinel{0xa5a5a5a5a5a5a5a5};
    std::uint32_t word{};
};
template <std::size_t Count>
void refused() {
    std::array<Cell, 2050> cells;
    const auto source = [&]() noexcept {
        return rgn::foundation_detail::MemberWordView<Cell, &Cell::word>{
            std::span<Cell>(cells).subspan(1, 2048)};
    };
    CbsWordPairCycleHint<decltype(source), InvalidResult<Count>> hint(source);
    hint.record({0, 1, 3, 7, 0, 0});
    const auto query = [](std::size_t a, std::size_t b) noexcept -> CbsRoutePairQuery {
        return {a, b, 3, 7, 0, 0};
    };
    integral_clique::require(!hint.possible({0, 1, 3, 7, 0, 0})
                                 && !hint.candidates({0, 1, 3, 7, 0, 0}, query),
                             "invalid extent published metadata");
    for (const auto& cell : cells)
        integral_clique::require(cell.word == 0 && cell.sentinel == 0xa5a5a5a5a5a5a5a5,
                                 "invalid extent changed borrowed storage");
}
inline void verify() {
    refused<0>();
    refused<1>();
    refused<2048>();
    std::cout << "history_extent_structure_refusals=5 result_refusals=3 cells_each=2050\n";
}
} // namespace cbs_test::pair_history_extent
