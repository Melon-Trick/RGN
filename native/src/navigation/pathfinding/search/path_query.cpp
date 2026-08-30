#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/query_options.h>
#include <beyond_the_stars/navigation/pathfinding/search/path_query.h>

#include <chrono>
#include <optional>

namespace beyond_the_stars::pathfinding_detail {

bool validPathQuery(Vec3 start, Vec3 goal, const QueryOptions& options) noexcept {
    return start.finite() && goal.finite() && options.valid();
}

std::optional<PathResult> queryInterruption(const QueryOptions& options) {
    if (options.execution.cancellationFlag && options.execution.cancellationFlag->load())
        return PathResult{PathStatus::cancelled, {}, "path query cancelled"};
    if (std::chrono::steady_clock::now() >= options.execution.deadline)
        return PathResult{PathStatus::timedOut, {}, "path query deadline exceeded"};
    return std::nullopt;
}

} // namespace beyond_the_stars::pathfinding_detail
