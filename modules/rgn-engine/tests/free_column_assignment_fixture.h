#pragma once
#include "assignment_cycle_floor_fixture.h"
#include "linear_assignment_fixture.h"
#include <rgn/framework/assignment/free_column_assignment.h>
#include <rgn/framework/assignment/primal_dual_kernel.h>

namespace framework_test::free_column_assignment {
using namespace linear_assignment;
using rgn::framework_detail::FreeColumnAssignment;
using rgn::framework_detail::FreeAssignmentColumnPreference;
// Preserve the original constant-matrix work/cancellation regressions separately
// from the optimized policy, whose state equivalence has its own shared fixture.
using RetainedFreeColumnAssignment =
    rgn::framework_detail::PrimalDualAssignmentKernel<FreeAssignmentColumnPreference>;
static_assert(rgn::framework_detail::AssignmentColumnPreference<FreeAssignmentColumnPreference>);
static_assert(rgn::framework_detail::LinearAssignmentPolicy<FreeColumnAssignment, Domain,
                                                          std::allocator<std::byte>>);
struct WrongPreference {
    bool operator()(std::size_t, std::size_t, std::span<const std::size_t>) const;
};
static_assert(!rgn::framework_detail::AssignmentColumnPreference<WrongPreference>);
static_assert(sizeof(FreeColumnAssignment) == sizeof(PrimalDualAssignment));

inline void rectangularCase(std::size_t rows, std::size_t columns, std::uint64_t seed,
                            int exponent, unsigned mode) {
    const auto matrix = costs(rows, columns, seed, exponent, mode);
    LinearAssignmentWorkspace storage(admittedExtent(rows, columns));
    Domain domain{matrix, columns, 100000, 0, {}};
    const auto result = FreeColumnAssignment{}(domain, storage);
    const auto optimum = exhaustive(matrix, rows, columns, 0, 0, 0.);
    require(result == (std::isfinite(optimum) ? Status::complete : Status::noAssignment),
            "free-column feasibility differs from independent enumeration");
    if (result == Status::complete)
        require(assigned(matrix, storage) == optimum,
                "free-column objective differs from independent enumeration");
}
inline std::size_t rectangular() {
    std::size_t cases{};
    for (const auto& shape : std::array{std::pair{0U, 0U}, std::pair{0U, 3U},
                                      std::pair{1U, 3U}, std::pair{2U, 2U},
                                      std::pair{3U, 5U}, std::pair{4U, 6U}})
        for (int exponent : {-1074, -10, 0, 900})
            for (unsigned mode = 0; mode < 4; ++mode)
                for (std::uint64_t seed = 0; seed < 32; ++seed) {
                    rectangularCase(shape.first, shape.second, seed, exponent, mode);
                    ++cases;
                }
    return cases;
}
inline void cancellation(std::size_t count, std::span<const double> matrix) {
    for (std::size_t limit : {0U, 1U, 3U, 11U}) {
        LinearAssignmentWorkspace stopped(admittedExtent(count, count));
        Domain controlled{matrix, count, limit, 0, {}};
        bool refused = false;
        try {
            static_cast<void>(RetainedFreeColumnAssignment{}(controlled, stopped));
        } catch (const Stopped&) {
            refused = true;
        }
        require(refused && controlled.checks == limit,
                "free-column preference bypassed host cancellation");
    }
}
inline void degenerate() {
    for (std::size_t count : {2U, 8U, 24U, 64U}) {
        std::vector<double> matrix(count * count, 0.);
        LinearAssignmentWorkspace before(admittedExtent(count, count));
        LinearAssignmentWorkspace after(admittedExtent(count, count));
        Domain old{matrix, count, 10000000, 0, {}}, now{matrix, count, 10000000, 0, {}};
        require(PrimalDualAssignment{}(old, before) == Status::complete
                    && RetainedFreeColumnAssignment{}(now, after) == Status::complete,
                "constant matrix refused");
        require(assigned(matrix, before) == assigned(matrix, after)
                    && now.checks == 2 * count * (count + 1) && now.checks < old.checks,
                "free column must end an equal-cost augmentation without a matched chain");
        std::cout << "free_column_count=" << count << " ascending_checks=" << old.checks
                  << " free_checks=" << now.checks << '\n';
        cancellation(count, matrix);
    }
}
inline void preference() {
    const std::array<std::size_t, 4> owners{2, 1, 0, 0};
    const FreeAssignmentColumnPreference choose;
    require(!choose(2, 0, owners) && choose(2, 1, owners) && !choose(1, 2, owners)
                && !choose(3, 2, owners), "equal-cost free preference and sentinel contract");
}
inline void verify() {
    preference();
    const auto matrices = rectangular();
    const auto graphs = assignment_cycle_test::finite<FreeColumnAssignment>(4, 3)
                        + assignment_cycle_test::finite<FreeColumnAssignment>(5, 1);
    degenerate();
    linear_assignment::pmr<FreeColumnAssignment>();
    std::cout << "free_column_matrices=" << matrices << " integer_cycle_graphs=" << graphs
              << " constant_shapes=4 cancellations=16 pmr=5\n";
}
} // namespace framework_test::free_column_assignment
