#pragma once

#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>

namespace beyond_the_stars {

/// Computes geometric polyline length from Path::points.
/// @note This recomputes length and does not trust the cached Path::length field.
[[nodiscard]] float pathLength(const Path& path) noexcept;

} // namespace beyond_the_stars
