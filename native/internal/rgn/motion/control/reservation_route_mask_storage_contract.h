#pragma once
#include <cassert>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
namespace rgn::coordination_detail {
// Immutable query-wide storage capability admitted from maximum catalog route
// count, not current mask bits, identities, values, budgets or scene properties.
// Stored unsigned values preserve exact uint64 identities and numeric ordering.
// After initialization all mutations are subsets of an admitted mask. Widen
// before algorithms; never shift a narrow promoted int. No allocation, control
// credit or retained references. A layout refusing a count selects a wider one.
template <class Layout>
concept ReservationRouteMaskStorage =
    std::unsigned_integral<typename Layout::Storage>
    && requires(const Layout& layout, std::size_t count, std::uint64_t mask) {
           { layout.supports(count) } -> std::same_as<bool>;
           { layout.store(mask) } -> std::same_as<typename Layout::Storage>;
       };
// Value contract: caller proves mask fits (initial admitted width, then subsets).
// Shared by all storage layouts and mutations, including existing uint64 mocks.
template <std::unsigned_integral Word>
Word storeReservationRouteMask(std::uint64_t mask) {
    assert(mask <= std::numeric_limits<Word>::max());
    return static_cast<Word>(mask);
}
template <std::unsigned_integral Word>
void assignReservationRouteMask(Word& target, std::uint64_t mask) {
    target = storeReservationRouteMask<Word>(mask);
}
} // namespace rgn::coordination_detail
