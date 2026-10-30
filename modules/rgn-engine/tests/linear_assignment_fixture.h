#pragma once
#include <rgn/framework/assignment/linear_assignment_contract.h>
#include <rgn/framework/assignment/linear_assignment_workspace.h>
#include <rgn/framework/assignment/primal_dual_assignment.h>
#include <rgn/framework/memory/budget_memory_resource.h>
#include <rgn/framework/memory/peak_budget_memory_resource.h>
#include <rgn/framework/memory/retained_memory_budget.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <memory_resource>
#include <new>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace framework_test::linear_assignment {
using rgn::framework_detail::LinearAssignmentExtent;
using rgn::framework_detail::LinearAssignmentStatus;
using rgn::framework_detail::LinearAssignmentWorkspace;
using rgn::framework_detail::PrimalDualAssignment;
using Status = LinearAssignmentStatus;
inline void require(bool ok, const char* message) {
    if (!ok)
        throw std::runtime_error(message);
}
inline LinearAssignmentExtent admittedExtent(std::size_t rows, std::size_t columns) {
    const auto extent = LinearAssignmentExtent::admit(rows, columns);
    if (!extent)
        throw std::runtime_error("test assignment shape must be admitted");
    return *extent;
}
struct Stopped {};
struct Domain {
    std::span<const double> matrix;
    std::size_t columns{}, limit{}, checks{};
    std::vector<std::array<std::size_t, 3>> trace;
    void check() {
        trace.push_back({0, checks, 0});
        if (checks == limit)
            throw Stopped{};
        ++checks;
    }
    double cost(std::size_t row, std::size_t column) {
        check();
        trace.push_back({1, row, column});
        return matrix[row * columns + column];
    }
};
static_assert(rgn::framework_detail::
                  LinearAssignmentPolicy<PrimalDualAssignment, Domain, std::allocator<std::byte>>);
struct WrongCheck {
    int check();
    double cost(std::size_t, std::size_t);
};
struct WrongCost {
    void check();
    float cost(std::size_t, std::size_t);
};
static_assert(!rgn::framework_detail::LinearAssignmentDomain<WrongCheck>);
static_assert(!rgn::framework_detail::LinearAssignmentDomain<WrongCost>);

// Historical operation order, decomposed only after its untouched snapshot
// passed3840 direct state/trace comparisons. Raw snapshot retained in evidence.
// The independent permutation oracle below verifies the objective separately.
template <class Storage>
double referenceCosts(Domain& domain, Storage& s, std::size_t current, std::size_t& next) {
    double delta = std::numeric_limits<double>::infinity();
    const auto row = s.owner[current];
    for (std::size_t j = 1; j <= s.extent.columns(); ++j)
        if (!s.used[j]) {
            const double reduced = domain.cost(row - 1, j - 1) - s.u[row] - s.v[j];
            if (reduced < s.minimum[j]) {
                s.minimum[j] = reduced;
                s.previous[j] = current;
            }
            if (s.minimum[j] < delta) {
                delta = s.minimum[j];
                next = j;
            }
        }
    return delta;
}
template <class Storage>
bool referencePotential(Domain& domain, Storage& s, double delta) {
    for (std::size_t j = 0; j <= s.extent.columns(); ++j) {
        domain.check();
        if (s.used[j]) {
            s.u[s.owner[j]] += delta;
            s.v[j] -= delta;
            if (!std::isfinite(s.u[s.owner[j]]) || !std::isfinite(s.v[j]))
                return false;
        } else
            s.minimum[j] -= delta;
    }
    return true;
}
template <class Storage>
void referenceConnect(Storage& s, std::size_t current) {
    do {
        const auto next = s.previous[current];
        s.owner[current] = s.owner[next];
        current = next;
    } while (current);
}
template <class Storage>
Status referenceRow(Domain& domain, Storage& s, std::size_t row) {
    domain.check();
    s.owner[0] = row;
    std::fill(s.minimum.begin(), s.minimum.end(), std::numeric_limits<double>::infinity());
    std::fill(s.used.begin(), s.used.end(), false);
    std::size_t current{};
    do {
        s.used[current] = true;
        std::size_t next{};
        const auto delta = referenceCosts(domain, s, current, next);
        if (!std::isfinite(delta))
            return Status::noAssignment;
        if (!referencePotential(domain, s, delta))
            return Status::nonFinitePotential;
        current = next;
    } while (s.owner[current] != 0);
    referenceConnect(s, current);
    return Status::complete;
}
template <class Allocator>
Status legacy(Domain& domain, LinearAssignmentWorkspace<Allocator>& s) {
    for (std::size_t row = 1; row <= s.extent.rows(); ++row) {
        const auto status = referenceRow(domain, s, row);
        if (status != Status::complete)
            return status;
    }
    return Status::complete;
}
inline double exhaustive(std::span<const double> matrix,
                         std::size_t rows,
                         std::size_t columns,
                         std::size_t row,
                         std::uint64_t used,
                         double sum) {
    if (row == rows)
        return sum;
    double best = std::numeric_limits<double>::infinity();
    for (std::size_t c = 0; c < columns; ++c)
        if (!(used & (std::uint64_t{1} << c)))
            best = std::min(best,
                            exhaustive(matrix,
                                       rows,
                                       columns,
                                       row + 1,
                                       used | (std::uint64_t{1} << c),
                                       sum + matrix[row * columns + c]));
    return best;
}
template <class Allocator>
double assigned(std::span<const double> matrix, const LinearAssignmentWorkspace<Allocator>& s) {
    double total = 0.;
    std::vector<bool> seen(s.extent.rows());
    for (std::size_t c = 1; c <= s.extent.columns(); ++c)
        if (s.owner[c]) {
            require(s.owner[c] <= s.extent.rows() && !seen[s.owner[c] - 1],
                    "assignment row ownership");
            seen[s.owner[c] - 1] = true;
            total += matrix[(s.owner[c] - 1) * s.extent.columns() + c - 1];
        }
    require(std::all_of(seen.begin(), seen.end(), [](bool v) { return v; }),
            "assignment covers every row");
    return total;
}
inline Status run(Domain& d, LinearAssignmentWorkspace<>& s, bool reference) {
    try {
        return reference ? legacy(d, s) : PrimalDualAssignment{}(d, s);
    } catch (const Stopped&) {
        return static_cast<Status>(3);
    }
}
inline void compare(std::span<const double> matrix,
                    LinearAssignmentExtent extent,
                    std::size_t limit,
                    bool exactOracle) {
    LinearAssignmentWorkspace before(extent), after(extent);
    Domain old{matrix, extent.columns(), limit, 0, {}}, now{matrix, extent.columns(), limit, 0, {}};
    const auto original = run(old, before, true), current = run(now, after, false);
    require(original == current && old.checks == now.checks && old.trace == now.trace,
            "historical checks/cost reads/refusal trace");
    require(before.owner == after.owner && before.previous == after.previous
                && before.used == after.used,
            "historical assignment and partial augmentation exact");
    require(before.u == after.u && before.v == after.v && before.minimum == after.minimum,
            "historical reduced costs exact");
    if (current == Status::complete && exactOracle)
        require(assigned(matrix, after)
                    == exhaustive(matrix, extent.rows(), extent.columns(), 0, 0, 0.),
                "assignment differs from independent permutation oracle");
}
inline std::vector<double>
costs(std::size_t rows, std::size_t columns, std::uint64_t seed, int exponent, unsigned mode) {
    std::vector<double> result;
    result.reserve(rows * columns);
    for (std::size_t r = 0; r < rows; ++r)
        for (std::size_t c = 0; c < columns; ++c) {
            seed = seed * 6364136223846793005ULL + 1442695040888963407ULL;
            double value = std::scalbn(static_cast<double>((seed >> 32) % 7), exponent);
            if (mode == 1)
                value = std::scalbn(2., exponent);
            if (mode == 2 && (seed >> 20) % 3 == 0)
                value = std::numeric_limits<double>::infinity();
            if (mode == 3 && r == rows - 1)
                value = std::numeric_limits<double>::infinity();
            result.push_back(value);
        }
    return result;
}
inline std::size_t traces() {
    std::size_t cases = 0;
    for (const auto& shape : std::array{std::pair{0U, 0U},
                                        std::pair{0U, 3U},
                                        std::pair{1U, 3U},
                                        std::pair{2U, 2U},
                                        std::pair{3U, 5U},
                                        std::pair{4U, 6U}})
        for (int exponent : {-1074, -10, 0, 900})
            for (unsigned mode = 0; mode < 4; ++mode)
                for (std::uint64_t seed = 0; seed < 8; ++seed) {
                    const auto matrix = costs(shape.first, shape.second, seed, exponent, mode);
                    for (std::size_t limit : {0U, 1U, 3U, 11U, 10000U}) {
                        compare(matrix, admittedExtent(shape.first, shape.second), limit, true);
                        ++cases;
                    }
                }
    return cases;
}
inline void extremes() {
    require(!LinearAssignmentExtent::admit(2, 1)
                && !LinearAssignmentExtent::admit(0, std::numeric_limits<std::size_t>::max()),
            "extent refuses before sentinel overflow");
    const std::array<double, 4> large{std::numeric_limits<double>::max(),
                                      std::numeric_limits<double>::max(),
                                      std::numeric_limits<double>::max(),
                                      std::numeric_limits<double>::max()};
    compare(large, admittedExtent(2, 2), 10000, false);
}
template <class Assignment = PrimalDualAssignment>
inline void pmr() {
    using Allocator = std::pmr::polymorphic_allocator<std::byte>;
    std::size_t successfulBytes = 0;
    for (std::size_t budget : {0U, 8U, 32U, 128U, 1024U}) {
        rgn::RetainedMemoryBudget ledger(budget);
        rgn::foundation_detail::BudgetMemoryResource admitted(ledger);
        std::size_t peak = 0;
        rgn::foundation_detail::PeakBudgetMemoryResource measured(admitted, ledger, peak);
        bool success = false;
        try {
            LinearAssignmentWorkspace<Allocator> storage(admittedExtent(3, 5),
                                                         Allocator(&measured));
            const auto before = ledger.used();
            const auto matrix = costs(3, 5, 7, 0, 0);
            Domain domain{matrix, 5, 10000, 0, {}};
            require(Assignment{}(domain, storage) == Status::complete,
                    "PMR assignment complete");
            require(ledger.used() == before && peak == before, "kernel has no extra allocation");
            successfulBytes = before;
            success = true;
        } catch (const rgn::foundation_detail::MemoryBudgetExceeded&) {
            require(!success, "workspace admission failure precedes completion");
        }
        require(ledger.used() == 0, "constructor refusal or completed query releases every byte");
        require(success == (budget == 1024), "bounded workspace admission");
    }
    require(successfulBytes > 128 && successfulBytes < 1024, "workspace finite scratch");
}
inline void verify() {
    const auto count = traces();
    extremes();
    pmr();
    std::cout << "assignment_trace_cases=" << count
              << " oracle=permutations shape_refusals=2 structural_refusals=2 pmr=5\n";
}
} // namespace framework_test::linear_assignment
