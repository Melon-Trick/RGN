#pragma once
#include <beyond_the_stars/framework/memory/shared_budget_allocator.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <array>
#include <cstddef>
#include <optional>
#include <span>

namespace beyond_the_stars::moving_formation_detail {
// Conservative world-space bounds of one linearly swept reservation sphere.
// Scratch belongs to Work's memory ledger and is reused across certified ticks.
struct FormationSweepBounds {
    std::array<double, 3> low{}, high{};
    std::size_t member{};
};
struct Work;
struct FormationSweepInput {
    std::span<const Vec3> from, to;
    // Empty selects each agent's world reservation offset; otherwise same-frame offsets.
    std::span<const Vec3> offsets;
};
// Return a conflicting member, or no value after certifying every potentially overlapping
// linear sphere sweep. Scratch starts empty and must not be modified between calls; only
// its index permutation is retained. Every call regenerates bounds and verifies ordering,
// including after refusal/cancellation or changed geometry. Callers may clear it to reset.
// Scratch has caller-controlled lifetime; quotas/cancellation use Work.
std::optional<std::size_t>
separationConflict(Work&,
                   const FormationSweepInput&,
                   foundation_detail::SharedBudgetVector<FormationSweepBounds>&);
} // namespace beyond_the_stars::moving_formation_detail
