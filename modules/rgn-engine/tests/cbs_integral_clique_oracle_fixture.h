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
namespace cbs_test::integral_clique {
inline void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
inline std::uint64_t
oracle(std::size_t count, const std::vector<std::uint64_t>& edges, std::uint64_t maximumWeight) {
    const auto radix = maximumWeight + 1;
    std::uint64_t assignments = 1;
    for (std::size_t i = 0; i < count; ++i)
        assignments *= radix;
    auto best = std::numeric_limits<std::uint64_t>::max();
    for (std::uint64_t code = 0; code < assignments; ++code) {
        auto rest = code;
        std::vector<std::uint64_t> values(count);
        std::uint64_t sum{};
        for (auto& value : values) {
            value = rest % radix;
            rest /= radix;
            sum += value;
        }
        bool feasible = true;
        std::size_t edge{};
        for (std::size_t i = 0; i < count; ++i)
            for (std::size_t j = i + 1; j < count; ++j)
                feasible = feasible && values[i] + values[j] >= edges[edge++];
        if (feasible)
            best = std::min(best, sum);
    }
    return best;
}
} // namespace cbs_test::integral_clique
