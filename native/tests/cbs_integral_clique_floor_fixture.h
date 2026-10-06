#pragma once
#include <rgn/framework/math/integral_clique_floor.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <vector>

#include "cbs_integral_clique_oracle_fixture.h"
namespace cbs_test::integral_clique_floor {
using integral_clique::oracle;
using integral_clique::require;
inline std::size_t uniform() {
    std::size_t cases{};
    for (std::size_t count = 0; count <= 7; ++count)
        for (std::uint64_t weight = 0; weight <= 5; ++weight) {
            const auto edges = count < 2 ? 0 : count * (count - 1) / 2;
            const auto actual = rgn::framework_detail::integralCliqueFloor(count, weight);
            require(actual
                        && *actual
                               == oracle(count, std::vector<std::uint64_t>(edges, weight), weight),
                    "uniform clique minimum differs from exhaustive assignments");
            ++cases;
        }
    return cases;
}
inline std::size_t weighted() {
    std::size_t cases{};
    for (std::uint64_t code = 0; code < 4096; ++code) {
        auto rest = code;
        std::vector<std::uint64_t> edges(6);
        for (auto& edge : edges) {
            edge = rest % 4;
            rest /= 4;
        }
        const auto minimum = *std::min_element(edges.begin(), edges.end());
        const auto maximum = *std::max_element(edges.begin(), edges.end());
        const auto expected = oracle(4, edges, maximum);
        const auto actual = rgn::framework_detail::integralCliqueFloor(4, minimum);
        require(actual && *actual <= expected, "weighted clique floor exceeds feasible optimum");
        const auto before = edges;
        constexpr std::array<std::size_t, 6> reversed{{5, 4, 2, 3, 1, 0}};
        for (std::size_t i = 0; i < edges.size(); ++i)
            edges[i] = before[reversed[i]];
        require(oracle(4, edges, maximum) == expected,
                "independent vertex reversal changed optimum");
        ++cases;
    }
    return cases;
}
inline void limits() {
    constexpr auto maximum = std::numeric_limits<std::uint64_t>::max();
    require(rgn::framework_detail::integralCliqueFloor(2, maximum) == maximum,
            "full-width two-variable bound truncated");
    require(!rgn::framework_detail::integralCliqueFloor(3, maximum), "overflow published");
    require(rgn::framework_detail::integralCliqueFloor(maximum, 1) == maximum - 1,
            "full-width count failed");
    require(rgn::framework_detail::integralCliqueFloor(maximum, 2) == maximum,
            "exact upper boundary refused");
    require(!rgn::framework_detail::integralCliqueFloor(maximum, 3), "sum overflow published");
}
inline void verify() {
    const auto a = uniform(), b = weighted();
    limits();
    std::cout << "uniform=" << a << " weighted=" << b << " overflow=5\n";
}
} // namespace cbs_test::integral_clique_floor
