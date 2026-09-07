#pragma once

#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <optional>
namespace beyond_the_stars::foundation_detail {
class BudgetMemoryResource;
}

namespace beyond_the_stars::pathfinding_detail {

struct HierarchyCorridor;

struct PreparedPathQuery {
    const Volume& volume;
    Vec3 requestedStart;
    Vec3 requestedGoal;
    const QueryOptions& options;
    Int3 start;
    Int3 goal;
    std::uint64_t revision;
    const HierarchyCorridor* corridor{};
    // Borrowed from executePathQuery; never escapes into returned Path payloads.
    foundation_detail::BudgetMemoryResource* scratch{};
};

[[nodiscard]] bool validPathQuery(Vec3 start, Vec3 goal, const QueryOptions& options) noexcept;
[[nodiscard]] std::optional<PathResult> queryInterruption(const QueryOptions& options);

} // namespace beyond_the_stars::pathfinding_detail
