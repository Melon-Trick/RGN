#pragma once

#include <rgn/planning/core/navigation_pathing_types.h>

#include <cstddef>

namespace rgn {
class Volume;
struct QueryOptions;
namespace pathfinding_detail {
/// Captures the existing route against the same volume revision; never reroutes or truncates it.
[[nodiscard]] PathStatus
captureVolumeCorridor(const Volume& volume, Path& path, const QueryOptions& options);
} // namespace pathfinding_detail
} // namespace rgn
