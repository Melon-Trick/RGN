#pragma once

#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>

#include <optional>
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
};

[[nodiscard]] bool validPathQuery(
    Vec3 start, Vec3 goal, const QueryOptions& options) noexcept;
[[nodiscard]] std::optional<PathResult> queryInterruption(
    const QueryOptions& options);

} // namespace beyond_the_stars::pathfinding_detail
