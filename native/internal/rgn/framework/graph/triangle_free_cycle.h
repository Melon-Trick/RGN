#pragma once
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <optional>
namespace rgn::framework_detail {
// Immutable borrowed undirected simple word graph,0..64 actors. Validate ALL
// rows before reporting topology. Invalid extent/asymmetry/self loops/outside
// bits decline. A triangle-free cyclic connected component is an opportunity
// only: no weights, objective, allocation, feasibility or cost certificate.
template <class View>
concept UndirectedWordAdjacencyView = requires(const View& view, std::size_t i) {
    { view(i) } noexcept -> std::same_as<std::uint64_t>;
};
namespace triangle_free_cycle_detail {
template <UndirectedWordAdjacencyView View>
bool valid(std::size_t count, const View& view) noexcept {
    const auto mask = count == 64 ? ~std::uint64_t{0} : (std::uint64_t{1} << count) - 1;
    for (std::size_t a = 0; a < count; ++a) {
        const auto row = view(a);
        if ((row & ~mask) || (row & (std::uint64_t{1} << a)))
            return false;
        for (std::size_t b = a + 1; b < count; ++b)
            if (bool(row & (std::uint64_t{1} << b)) != bool(view(b) & (std::uint64_t{1} << a)))
                return false;
    }
    return true;
}
template <UndirectedWordAdjacencyView View>
bool triangle(std::uint64_t row, const View& view) noexcept {
    for (auto bits = row; bits; bits &= bits - 1)
        if (row & view(static_cast<std::size_t>(std::countr_zero(bits))))
            return true;
    return false;
}
template <UndirectedWordAdjacencyView View>
bool component(std::size_t start, const View& view, std::uint64_t& visited) noexcept {
    std::uint64_t frontier = std::uint64_t{1} << start;
    std::size_t vertices = 0, degree = 0;
    bool hasTriangle = false;
    while (frontier) {
        const auto a = static_cast<std::size_t>(std::countr_zero(frontier));
        frontier &= frontier - 1;
        visited |= std::uint64_t{1} << a;
        ++vertices;
        const auto row = view(a);
        degree += static_cast<std::size_t>(std::popcount(row));
        hasTriangle = hasTriangle || triangle_free_cycle_detail::triangle(row, view);
        frontier |= row & ~visited;
    }
    return !hasTriangle && degree / 2 >= vertices;
}
} // namespace triangle_free_cycle_detail
template <UndirectedWordAdjacencyView View>
std::optional<bool> triangleFreeCyclicComponent(std::size_t count, const View& view) noexcept {
    if (count > 64 || !triangle_free_cycle_detail::valid(count, view))
        return std::nullopt;
    std::uint64_t visited = 0;
    for (std::size_t a = 0; a < count; ++a)
        if (!(visited & (std::uint64_t{1} << a))
            && triangle_free_cycle_detail::component(a, view, visited))
            return true;
    return false;
}
} // namespace rgn::framework_detail
