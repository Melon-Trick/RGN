#pragma once
#include <rgn/framework/memory/member_word_view.h>
#include <rgn/framework/memory/unsigned_word_pair.h>

#include <array>
#include <iostream>
#include <span>
#include <stdexcept>
namespace framework_test::unsigned_word_pair {
struct Cell {
    std::uint64_t sentinel{0xa5a5a5a5a5a5a5a5};
    std::uint32_t word{0x76543210};
};
inline void roundTrip(std::array<Cell, 10>& cells, std::size_t start, std::uint64_t value) {
    const auto before = cells;
    const auto view =
        rgn::foundation_detail::MemberWordView<Cell, &Cell::word>{std::span<Cell>(cells)};
    const auto readonly = rgn::foundation_detail::MemberWordView<const Cell, &Cell::word>{
        std::span<const Cell>(cells)};
    rgn::foundation_detail::UnsignedWordPair::write(view, start, value);
    if (rgn::foundation_detail::UnsignedWordPair::read(view, start) != value
        || rgn::foundation_detail::UnsignedWordPair::read(readonly, start) != value
        || cells[start].word != static_cast<std::uint32_t>(value)
        || cells[start + 1].word != static_cast<std::uint32_t>(value >> 32))
        throw std::runtime_error("word pair lost full-width value or low-first representation");
    for (std::size_t i = 0; i < cells.size(); ++i)
        if (cells[i].sentinel != before[i].sentinel
            || ((i != start && i != start + 1) && cells[i].word != before[i].word))
            throw std::runtime_error("word pair touched cells outside its admitted two-word range");
}
inline void verify() {
    std::array<Cell, 10> cells;
    std::size_t checked{};
    for (unsigned bit = 0; bit < 64; ++bit)
        for (auto value : {std::uint64_t{0},
                           std::uint64_t{1} << bit,
                           ~(std::uint64_t{1} << bit),
                           ~std::uint64_t{0}})
            for (std::size_t start : {1U, 2U, 5U, 8U}) {
                roundTrip(cells, start, value);
                ++checked;
            }
    std::cout << "unsigned_word_pair_roundtrips=" << checked << " readonly_and_canaries=passed\n";
}
} // namespace framework_test::unsigned_word_pair
