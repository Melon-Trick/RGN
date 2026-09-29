#pragma once
#include <compare>
#include <cstddef>
#include <limits>
namespace beyond_the_stars::compute_detail {
inline constexpr auto absent = std::numeric_limits<std::size_t>::max();
struct Edge {
    std::size_t from{}, to{};
    double cost{};
};
struct Score {
    double cost{std::numeric_limits<double>::infinity()};
    std::size_t hops{absent};
    auto operator<=>(const Score&) const = default;
};
struct BatchResult {
    bool converged{};
    std::size_t expanded{};
};
struct BatchMetrics {
    double uploadMs{}, constructionMs{}, searchMs{}, downloadMs{}, totalMs{};
    std::size_t bytes{}, iterations{};
};
} // namespace beyond_the_stars::compute_detail
