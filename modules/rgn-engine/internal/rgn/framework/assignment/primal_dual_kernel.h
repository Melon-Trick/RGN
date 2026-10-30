#pragma once
#include <rgn/framework/assignment/column_preference_contract.h>
#include <rgn/framework/assignment/linear_assignment_contract.h>
#include <rgn/framework/assignment/linear_assignment_workspace.h>

#include <cmath>
#include <cstddef>
#include <limits>
#include <utility>

namespace rgn::framework_detail {
/// Shared rectangular Hungarian augmentation and work/cancellation kernel.
/// Only exact reduced-cost ties depend on the owned stateless preference.
template <AssignmentColumnPreference Preference,
          AssignmentPotentialWork PotentialWork = AssignmentPotentialWork::preserve>
class PrimalDualAssignmentKernel {
    static_assert(PotentialWork == AssignmentPotentialWork::preserve
                  || PotentialWork == AssignmentPotentialWork::omitZero);
    [[no_unique_address]] Preference preference_{};
    template <LinearAssignmentDomain Domain, class Workspace>
    std::pair<double, std::size_t>
    nextColumn(Domain& domain, Workspace& storage, std::size_t current) const {
        const auto row = storage.owner[current];
        double delta = std::numeric_limits<double>::infinity();
        std::size_t next{};
        for (std::size_t j = 1; j <= storage.extent.columns(); ++j)
            if (!storage.used[j]) {
                const double reduced = domain.cost(row - 1, j - 1) - storage.u[row] - storage.v[j];
                if (reduced < storage.minimum[j]) {
                    storage.minimum[j] = reduced;
                    storage.previous[j] = current;
                }
                if (storage.minimum[j] < delta
                    || (storage.minimum[j] == delta && preference_(j, next, storage.owner))) {
                    delta = storage.minimum[j];
                    next = j;
                }
            }
        return {delta, next};
    }

    template <LinearAssignmentDomain Domain, class Workspace>
    static bool advancePotentials(Domain& domain, Workspace& storage, double delta) {
        if constexpr (PotentialWork == AssignmentPotentialWork::omitZero) {
            // Fresh storage starts with finite potentials; every nonzero update
            // checks their finiteness before another step. Zero changes no value
            // or ordering decision. Keep the step checkpoint, omit column no-ops.
            if (delta == 0.) {
                domain.check();
                return true;
            }
        }
        for (std::size_t j = 0; j <= storage.extent.columns(); ++j) {
            domain.check();
            if (storage.used[j]) {
                storage.u[storage.owner[j]] += delta;
                storage.v[j] -= delta;
                if (!std::isfinite(storage.u[storage.owner[j]]) || !std::isfinite(storage.v[j]))
                    return false;
            } else
                storage.minimum[j] -= delta;
        }
        return true;
    }

    template <class Workspace>
    static void publishAugmentation(Workspace& storage, std::size_t current) {
        do {
            const auto next = storage.previous[current];
            storage.owner[current] = storage.owner[next];
            current = next;
        } while (current);
    }

    template <LinearAssignmentDomain Domain, class Workspace>
    LinearAssignmentStatus augment(Domain& domain, Workspace& storage, std::size_t i) const {
        domain.check();
        storage.owner[0] = i;
        storage.resetSearch();
        std::size_t current{};
        do {
            storage.used[current] = true;
            const auto [delta, next] = nextColumn(domain, storage, current);
            if (!std::isfinite(delta))
                return LinearAssignmentStatus::noAssignment;
            if (!advancePotentials(domain, storage, delta))
                return LinearAssignmentStatus::nonFinitePotential;
            current = next;
        } while (storage.owner[current] != 0);
        publishAugmentation(storage, current);
        return LinearAssignmentStatus::complete;
    }

public:
    template <LinearAssignmentDomain Domain, class Allocator>
    LinearAssignmentStatus operator()(Domain& domain,
                                      LinearAssignmentWorkspace<Allocator>& storage) const {
        for (std::size_t i = 1; i <= storage.extent.rows(); ++i) {
            const auto status = augment(domain, storage, i);
            if (status != LinearAssignmentStatus::complete)
                return status;
        }
        return LinearAssignmentStatus::complete;
    }
};
} // namespace rgn::framework_detail
