#pragma once
#include <rgn/framework/assignment/linear_assignment_contract.h>
#include <rgn/framework/assignment/linear_assignment_workspace.h>
#include <rgn/framework/assignment/primal_dual_assignment.h>
#include <rgn/framework/math/integral_permutation_cycle_floor.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <numeric>
#include <span>
#include <stdexcept>
#include <vector>
namespace assignment_cycle_test {
using namespace rgn::framework_detail;
inline void require(bool ok, const char* message) {
    if (!ok)
        throw std::runtime_error(message);
}
struct Domain {
    std::span<const std::uint64_t> weights;
    std::size_t count;
    std::uint64_t maximum;
    std::size_t checks = 0, reads = 0;
    void check() {
        ++checks;
    }
    double cost(std::size_t a, std::size_t b) {
        ++reads;
        return static_cast<double>(maximum - weights[a * count + b]);
    }
};
inline std::uint64_t
cover(std::size_t count, std::span<const std::uint64_t> weights, std::uint64_t maximum) {
    std::uint64_t extent = 1;
    for (std::size_t i = 0; i < count; ++i)
        extent *= maximum + 1;
    auto best = std::numeric_limits<std::uint64_t>::max();
    for (std::uint64_t code = 0; code < extent; ++code) {
        std::array<std::uint64_t, 5> values{};
        auto rest = code;
        std::uint64_t total = 0;
        for (std::size_t i = 0; i < count; ++i) {
            values[i] = rest % (maximum + 1);
            rest /= maximum + 1;
            total += values[i];
        }
        bool valid = true;
        for (std::size_t a = 0; a < count; ++a)
            for (std::size_t b = a + 1; b < count; ++b)
                valid &= values[a] + values[b] >= weights[a * count + b];
        if (valid)
            best = std::min(best, total);
    }
    return best;
}
inline std::uint64_t
allPermutations(std::size_t count, std::span<const std::uint64_t> weights, std::uint64_t optimum) {
    std::vector<std::size_t> successor(count);
    std::iota(successor.begin(), successor.end(), std::size_t{0});
    std::uint64_t maximum = 0;
    const auto next = [&](std::size_t a) noexcept { return successor[a]; };
    const auto weight = [&](std::size_t a, std::size_t b) noexcept {
        return weights[a * count + b];
    };
    do {
        const auto floor = integralPermutationCycleFloor(count, next, weight);
        require(floor && *floor <= optimum, "a cycle cover exceeds independent integer cover");
        std::uint64_t sum = 0;
        for (std::size_t a = 0; a < count; ++a)
            sum += weight(a, next(a));
        maximum = std::max(maximum, sum);
    } while (std::next_permutation(successor.begin(), successor.end()));
    return maximum;
}
template <class Assignment = PrimalDualAssignment>
inline void
solve(std::size_t count, std::span<const std::uint64_t> weights, std::uint64_t maximum) {
    const auto optimum = cover(count, weights, maximum);
    const auto expected = allPermutations(count, weights, optimum);
    const auto extent = LinearAssignmentExtent::admit(count, count);
    require(bool(extent), "finite assignment extent");
    LinearAssignmentWorkspace storage(*extent);
    Domain domain{weights, count, maximum};
    require(Assignment{}(domain, storage) == LinearAssignmentStatus::complete,
            "shared assignment refused finite weights");
    const auto next = [&](std::size_t a) noexcept { return storage.owner[a + 1] - 1; };
    const auto weight = [&](std::size_t a, std::size_t b) noexcept {
        return weights[a * count + b];
    };
    std::uint64_t sum = 0;
    for (std::size_t a = 0; a < count; ++a)
        sum += weight(a, next(a));
    const auto floor = integralPermutationCycleFloor(count, next, weight);
    require(sum == expected && floor && *floor <= optimum && domain.checks > 0 && domain.reads > 0,
            "shared assignment/original integer certificate mismatch");
}
template <class Assignment = PrimalDualAssignment>
inline std::size_t finite(std::size_t count, std::uint64_t maximum) {
    std::uint64_t extent = 1;
    for (std::size_t a = 0; a < count; ++a)
        for (std::size_t b = a + 1; b < count; ++b)
            extent *= maximum + 1;
    std::vector<std::uint64_t> weights(count * count);
    for (std::uint64_t code = 0; code < extent; ++code) {
        auto rest = code;
        for (std::size_t a = 0; a < count; ++a)
            for (std::size_t b = a + 1; b < count; ++b) {
                weights[a * count + b] = weights[b * count + a] = rest % (maximum + 1);
                rest /= maximum + 1;
            }
        solve<Assignment>(count, weights, maximum);
    }
    return static_cast<std::size_t>(extent);
}
inline void refusals() {
    std::array<std::size_t, 64> successor{};
    std::iota(successor.begin(), successor.end(), std::size_t{0});
    const auto next = [&](std::size_t a) noexcept { return successor[a]; };
    std::size_t reads = 0;
    const auto zero = [&](std::size_t, std::size_t) noexcept -> std::uint64_t {
        ++reads;
        return 0;
    };
    require(integralPermutationCycleFloor(0, next, zero) == 0 && reads == 0,
            "empty packing borrowed an absent view");
    require(!integralPermutationCycleFloor(65, next, zero) && reads == 0,
            "unsupported packing read views");
    successor[0] = 64;
    require(!integralPermutationCycleFloor(64, next, zero) && reads == 0,
            "out-of-range successor read a weight");
    successor[0] = 1;
    require(!integralPermutationCycleFloor(64, next, zero) && reads == 0,
            "duplicate successor read a weight");
    successor[0] = 0;
    require(integralPermutationCycleFloor(64, next, zero) == 0 && reads == 64, "64 actor boundary");
    const auto poison = [](std::size_t, std::size_t) noexcept -> std::uint64_t { return 1; };
    require(!integralPermutationCycleFloor(1, next, poison),
            "positive self loop forged a coupling floor");
    successor[0] = 1;
    successor[1] = 0;
    const auto largest = [](std::size_t, std::size_t) noexcept -> std::uint64_t {
        return std::numeric_limits<std::uint64_t>::max();
    };
    require(!integralPermutationCycleFloor(2, next, largest), "cycle sum overflow wrapped");
    successor[0] = 1;
    successor[1] = 2;
    successor[2] = 0;
    successor[3] = 4;
    successor[4] = 5;
    successor[5] = 3;
    require(integralPermutationCycleFloor(6, next, poison) == 4,
            "disjoint odd cycles lose independent ceil");
}
inline void verify() {
    const auto cases = finite(4, 3) + finite(5, 1);
    refusals();
    std::cout << "global_cycle_graphs=" << cases
              << " permutations=all integer_oracle=independent refusals=5 actor_boundary=64 "
                 "odd_components=4\n";
}
} // namespace assignment_cycle_test
