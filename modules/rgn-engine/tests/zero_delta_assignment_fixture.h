#pragma once
#include <rgn/framework/assignment/free_column_assignment.h>
#include <rgn/framework/assignment/primal_dual_kernel.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <utility>
#include <vector>

#include "linear_assignment_fixture.h"

namespace framework_test::zero_delta_assignment {
using namespace linear_assignment;
using LegacyFreeColumn = rgn::framework_detail::PrimalDualAssignmentKernel<
    rgn::framework_detail::FreeAssignmentColumnPreference>;
using rgn::framework_detail::FreeColumnAssignment;

inline auto costReads(const std::vector<std::array<std::size_t, 3>>& trace) {
    std::vector<std::array<std::size_t, 3>> result;
    for (const auto& item : trace)
        if (item[0] == 1)
            result.push_back(item);
    return result;
}

inline void compareCase(
    std::size_t rows, std::size_t columns, std::uint64_t seed, int exponent, unsigned mode) {
    const auto matrix = costs(rows, columns, seed, exponent, mode);
    LinearAssignmentWorkspace before(admittedExtent(rows, columns));
    LinearAssignmentWorkspace after(admittedExtent(rows, columns));
    Domain old{matrix, columns, 10000000, 0, {}}, now{matrix, columns, 10000000, 0, {}};
    const auto original = LegacyFreeColumn{}(old, before);
    const auto current = FreeColumnAssignment{}(now, after);
    require(original == current && before.owner == after.owner && before.previous == after.previous
                && before.used == after.used && before.u == after.u && before.v == after.v
                && before.minimum == after.minimum,
            "zero potential steps preserve owners, ties and numerical workspace");
    require(now.checks <= old.checks && costReads(old.trace) == costReads(now.trace),
            "only redundant potential-update work may disappear");
    if (current == Status::complete)
        require(assigned(matrix, after) == exhaustive(matrix, rows, columns, 0, 0, 0.),
                "zero potential steps preserve the independently enumerated objective");
}

inline std::size_t variations(std::size_t rows, std::size_t columns) {
    std::size_t count{};
    for (int exponent : {-1074, -10, 0, 900})
        for (unsigned mode = 0; mode < 4; ++mode)
            for (std::uint64_t seed = 0; seed < 32; ++seed) {
                compareCase(rows, columns, seed, exponent, mode);
                ++count;
            }
    return count;
}

inline void constant(std::size_t count) {
    const std::vector<double> matrix(count * count, 0.);
    LinearAssignmentWorkspace before(admittedExtent(count, count));
    LinearAssignmentWorkspace after(admittedExtent(count, count));
    Domain old{matrix, count, 10000000, 0, {}}, now{matrix, count, 10000000, 0, {}};
    require(LegacyFreeColumn{}(old, before) == Status::complete
                && FreeColumnAssignment{}(now, after) == Status::complete,
            "constant assignment remains feasible");
    require(old.checks == 2 * count * (count + 1) && now.checks == count * (count + 2)
                && before.owner == after.owner,
            "zero potential steps retain one checkpoint and the original tie order");
    std::cout << "zero_delta_count=" << count << " retained_checks=" << old.checks
              << " optimized_checks=" << now.checks << '\n';
}

inline void stopped(std::size_t limit, bool duringZeroStep) {
    constexpr std::size_t count = 8;
    const std::vector<double> matrix(count * count, 0.);
    LinearAssignmentWorkspace storage(admittedExtent(count, count));
    Domain domain{matrix, count, limit, 0, {}};
    bool refused{};
    try {
        static_cast<void>(FreeColumnAssignment{}(domain, storage));
    } catch (const Stopped&) {
        refused = true;
    }
    require(refused && domain.checks == limit, "zero steps retain cooperative cancellation");
    if (duringZeroStep)
        require(std::all_of(storage.owner.begin() + 1,
                            storage.owner.end(),
                            [](auto owner) { return owner == 0; }),
                "cancellation at the zero step precedes augmentation publication");
}

inline void verify() {
    std::size_t matrices{};
    for (auto shape : std::array{std::pair{0U, 0U},
                                 std::pair{0U, 3U},
                                 std::pair{1U, 3U},
                                 std::pair{2U, 2U},
                                 std::pair{3U, 5U},
                                 std::pair{4U, 6U}})
        matrices += variations(shape.first, shape.second);
    for (std::size_t count : {2U, 8U, 24U, 64U})
        constant(count);
    for (std::size_t limit : {0U, 1U, 3U, 9U, 79U})
        stopped(limit, limit == 9);
    std::cout << "zero_delta_workspace_cases=" << matrices
              << " constant_shapes=4 cancellation_limits=5\n";
}
} // namespace framework_test::zero_delta_assignment
