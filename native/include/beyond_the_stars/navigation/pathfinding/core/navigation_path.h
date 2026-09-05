#pragma once

#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>

namespace beyond_the_stars {

/// Computes geometric polyline length from Path::points.
/// @note This recomputes length and does not trust the cached Path::length field.
[[nodiscard]] float pathLength(const Path& path) noexcept;

/// Retained buffers and corridor snapshot payloads, excluding sizeof(Path) and allocator metadata.
/// Shared snapshots are conservatively charged once per span, without a deduplication allocation.
/// Saturates on overflow so resource admission never treats an oversized path as cheap.
[[nodiscard]] std::size_t pathDynamicStorageBytes(const Path& path) noexcept;

} // namespace beyond_the_stars
