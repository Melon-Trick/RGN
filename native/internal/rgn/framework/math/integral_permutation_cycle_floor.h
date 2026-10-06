#pragma once
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
namespace rgn::framework_detail {
// Integer edge demands: feasible nonnegative integer x satisfies
// x_i+x_j >= weight(i,j) for every used non-self edge. A permutation decomposes
// into disjoint cycles; summing its edge constraints counts each vertex twice.
// Therefore sum over cycles ceil(sum_edges/2) is an admissible integral floor.
// Self loops must have weight0. It is not an exact weighted-cover solver.
// Borrow immutable noexcept successor/weight views synchronously, no allocation
// or retained pointer. Validate the full bijection before any weight read.
// This word-based kernel supports0..64 vertices; overflow/invalid declines,
// never infeasibility. Caller certifies integer demands/quantum/objective.
template <class Successor, class Weight>
concept IntegralCyclePackingViews =
    requires(const Successor& successor, const Weight& weight, std::size_t a, std::size_t b) {
        { successor(a) } noexcept -> std::same_as<std::size_t>;
        { weight(a, b) } noexcept -> std::same_as<std::uint64_t>;
    };
namespace integral_cycle_detail {
template <class Successor>
bool bijection(std::size_t count, const Successor& successor) noexcept {
    std::uint64_t targets = 0;
    for (std::size_t i = 0; i < count; ++i) {
        const auto next = successor(i);
        if (next >= count || (targets & (std::uint64_t{1} << next)))
            return false;
        targets |= std::uint64_t{1} << next;
    }
    return true;
}
template <class Successor, class Weight>
std::optional<std::uint64_t> cycle(std::size_t start,
                                   const Successor& successor,
                                   const Weight& weight,
                                   std::uint64_t& visited) noexcept {
    std::size_t current = start;
    std::uint64_t sum = 0;
    do {
        visited |= std::uint64_t{1} << current;
        const auto next = successor(current);
        const auto edge = weight(current, next);
        if ((current == next && edge != 0)
            || edge > std::numeric_limits<std::uint64_t>::max() - sum)
            return std::nullopt;
        sum += edge;
        current = next;
    } while (current != start);
    return sum / 2 + sum % 2;
}
} // namespace integral_cycle_detail
template <class Successor, class Weight>
    requires IntegralCyclePackingViews<Successor, Weight>
std::optional<std::uint64_t> integralPermutationCycleFloor(std::size_t count,
                                                           const Successor& successor,
                                                           const Weight& weight) noexcept {
    if (count > 64 || !integral_cycle_detail::bijection(count, successor))
        return std::nullopt;
    std::uint64_t visited = 0, total = 0;
    for (std::size_t start = 0; start < count; ++start) {
        if (visited & (std::uint64_t{1} << start))
            continue;
        const auto floor = integral_cycle_detail::cycle(start, successor, weight, visited);
        if (!floor || *floor > std::numeric_limits<std::uint64_t>::max() - total)
            return std::nullopt;
        total += *floor;
    }
    return total;
}
} // namespace rgn::framework_detail
