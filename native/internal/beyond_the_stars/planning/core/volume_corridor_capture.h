#pragma once

#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <cstddef>

namespace beyond_the_stars {
class Volume;
struct QueryOptions;
namespace pathfinding_detail {
/// Captures the existing route against the same volume revision; never reroutes or truncates it.
[[nodiscard]] PathStatus
captureVolumeCorridor(const Volume& volume, Path& path, const QueryOptions& options);
} // namespace pathfinding_detail
} // namespace beyond_the_stars
