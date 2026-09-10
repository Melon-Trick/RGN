#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_interruption.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/search/path_query.h>

#include <optional>

namespace beyond_the_stars::pathfinding_detail {

bool validPathQuery(Vec3 start, Vec3 goal, const QueryOptions& options) noexcept {
    return start.finite() && goal.finite() && options.valid();
}

std::optional<PathResult> queryInterruption(const QueryOptions& options) {
    const auto status = query_detail::interruptionStatus(options.execution);
    if (status == PathStatus::cancelled)
        return PathResult{PathStatus::cancelled, {}, "path query cancelled"};
    if (status == PathStatus::timedOut)
        return PathResult{PathStatus::timedOut, {}, "path query deadline exceeded"};
    return std::nullopt;
}

} // namespace beyond_the_stars::pathfinding_detail
