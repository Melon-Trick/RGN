#pragma once
#include <rgn/framework/graph/triangle_free_cycle.h>

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <stdexcept>
namespace framework_test::triangle_free_cycle {
inline void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
struct Graph {
    std::array<std::uint64_t, 64> rows{};
    std::uint64_t operator()(std::size_t a) const noexcept {
        return rows[a];
    }
};
inline void edge(Graph& g, std::size_t a, std::size_t b) {
    g.rows[a] |= std::uint64_t{1} << b;
    g.rows[b] |= std::uint64_t{1} << a;
}
inline bool
triple(std::uint64_t mask, const Graph& g, std::size_t a, std::size_t b, std::size_t c) {
    const auto selected =
        (std::uint64_t{1} << a) | (std::uint64_t{1} << b) | (std::uint64_t{1} << c);
    return (mask & selected) == selected && (g.rows[a] & (std::uint64_t{1} << b))
           && (g.rows[a] & (std::uint64_t{1} << c)) && (g.rows[b] & (std::uint64_t{1} << c));
}
inline bool triangle(std::uint64_t mask, const Graph& g) {
    for (std::size_t a = 0; a < 5; ++a)
        for (std::size_t b = a + 1; b < 5; ++b)
            for (std::size_t c = b + 1; c < 5; ++c)
                if (triple(mask, g, a, b, c))
                    return true;
    return false;
}
inline bool component(std::uint64_t mask, const Graph& g) {
    std::size_t degree = 0;
    for (std::size_t a = 0; a < 5; ++a)
        if (mask & (std::uint64_t{1} << a))
            degree += static_cast<std::size_t>(std::popcount(g.rows[a] & mask));
    return degree / 2 >= static_cast<std::size_t>(std::popcount(mask)) && !triangle(mask, g);
}
using Reach = std::array<std::array<bool, 5>, 5>;
inline Reach closure(const Graph& g) {
    std::array<std::array<bool, 5>, 5> reach{};
    for (std::size_t a = 0; a < 5; ++a)
        for (std::size_t b = 0; b < 5; ++b)
            reach[a][b] = (a == b) || (g.rows[a] & (std::uint64_t{1} << b));
    for (std::size_t k = 0; k < 5; ++k)
        for (std::size_t a = 0; a < 5; ++a)
            for (std::size_t b = 0; b < 5; ++b)
                reach[a][b] = reach[a][b] || (reach[a][k] && reach[k][b]);
    return reach;
}
inline std::uint64_t componentMask(std::size_t a, const Reach& reach) {
    std::uint64_t mask = 0;
    for (std::size_t b = 0; b < 5; ++b)
        if (reach[a][b])
            mask |= std::uint64_t{1} << b;
    return mask;
}
inline bool independent(const Graph& g) {
    const auto reach = closure(g);
    for (std::size_t a = 0; a < 5; ++a) {
        if (component(componentMask(a, reach), g))
            return true;
    }
    return false;
}
inline void compare(std::size_t code, const Graph& graph) {
    const auto result = rgn::framework_detail::triangleFreeCyclicComponent(5, graph);
    if (!result || *result != independent(graph))
        std::cerr << "oracle_mismatch code=" << code << " kernel=" << result.value_or(false)
                  << " oracle=" << independent(graph)
                  << " mask0=" << componentMask(0, closure(graph)) << "\n";
    require(result && *result == independent(graph), "triangle-free cycle contract failed");
}
inline void finite() {
    for (std::size_t code = 0; code < 1024; ++code) {
        Graph graph;
        std::size_t bit = 0;
        for (std::size_t a = 0; a < 5; ++a)
            for (std::size_t b = a + 1; b < 5; ++b) {
                if (code & (std::size_t{1} << bit))
                    edge(graph, a, b);
                ++bit;
            }
        compare(code, graph);
    }
}
inline void refusals() {
    Graph g;
    edge(g, 0, 1);
    edge(g, 1, 2);
    edge(g, 2, 3);
    edge(g, 3, 0);
    require(rgn::framework_detail::triangleFreeCyclicComponent(4, g) == true,
            "triangle-free cycle contract failed");
    auto invalid = g;
    invalid.rows[63] = std::uint64_t{1} << 63;
    require(!rgn::framework_detail::triangleFreeCyclicComponent(64, invalid),
            "triangle-free cycle contract failed");
    invalid = g;
    invalid.rows[3] = 0;
    require(!rgn::framework_detail::triangleFreeCyclicComponent(4, invalid),
            "triangle-free cycle contract failed");
    invalid = g;
    invalid.rows[0] |= 16;
    require(!rgn::framework_detail::triangleFreeCyclicComponent(4, invalid),
            "triangle-free cycle contract failed");
    require(!rgn::framework_detail::triangleFreeCyclicComponent(65, g),
            "triangle-free cycle contract failed");
    std::size_t reads = 0;
    const auto view = [&](std::size_t) noexcept -> std::uint64_t {
        ++reads;
        return 0;
    };
    require(rgn::framework_detail::triangleFreeCyclicComponent(0, view) == false && reads == 0,
            "triangle-free cycle contract failed");
    Graph boundary;
    for (std::size_t a = 0; a < 64; ++a)
        edge(boundary, a, (a + 1) % 64);
    require(rgn::framework_detail::triangleFreeCyclicComponent(64, boundary) == true,
            "triangle-free cycle contract failed");
    edge(g, 0, 2);
    require(rgn::framework_detail::triangleFreeCyclicComponent(4, g) == false,
            "triangle-free cycle contract failed");
}
inline void verify() {
    finite();
    refusals();
    std::cout << "triangle_free_graphs=1024 oracle_independent=passed ADL_homonym=passed "
                 "boundary64=passed\n";
}
} // namespace framework_test::triangle_free_cycle
