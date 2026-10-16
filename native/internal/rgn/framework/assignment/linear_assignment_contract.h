#pragma once
#include <rgn/framework/assignment/linear_assignment_workspace.h>

#include <concepts>

namespace rgn::framework_detail {
enum class LinearAssignmentStatus {
    complete,
    noAssignment,
    nonFinitePotential
};

/// Static work protocol for a potential update, independent of column ordering.
/// The historical protocol preserves every column checkpoint. An empty zero-delta
/// update may instead retain one checkpoint before augmentation continues.
enum class AssignmentPotentialWork {
    preserve,
    omitZero
};

/// Costs are nonnegative finite values or +infinity for forbidden edges.
/// Repeated reads refer to one immutable snapshot. check() and cost() retain
/// the caller's work/cancellation semantics and may throw; exceptions propagate.
/// Domain and workspace are borrowed synchronously, no publication on failure.
template <class Domain>
concept LinearAssignmentDomain = requires(Domain& domain, std::size_t row, std::size_t column) {
    { domain.check() } -> std::same_as<void>;
    { domain.cost(row, column) } -> std::same_as<double>;
};

/// Solve once using fresh zero-initialized storage of the admitted extent.
/// On complete, owner[j] is a one-based row or zero, with every row appearing
/// exactly once in columns1..m. Equal-cost ties follow the selected policy. Floating
/// arithmetic may affect optimality outside the caller's numerical contract;
/// consumers needing a certificate must independently verify original costs.
/// No allocation/callback retention, world semantics, objective or ABI here.
template <class Policy, class Domain, class Allocator>
concept LinearAssignmentPolicy =
    LinearAssignmentDomain<Domain>
    && requires(
        const Policy& policy, Domain& domain, LinearAssignmentWorkspace<Allocator>& storage) {
           { policy(domain, storage) } -> std::same_as<LinearAssignmentStatus>;
       };
} // namespace rgn::framework_detail
