#pragma once

#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

namespace beyond_the_stars {

class RetainedMemoryBudget;

/// Computes geometric polyline length from Path::points.
/// @note This recomputes length and does not trust the cached Path::length field.
[[nodiscard]] float pathLength(const Path& path) noexcept;

/// Checks identity, adjacent endpoint indices and non-overlapping query order. Does not prove
/// corridor attachment or physical executability. Empty occurrence lists are structurally valid.
[[nodiscard]] bool validPathDiscontinuities(const Path& path) noexcept;

/// Extracts an inclusive execution range, preserving revisions, query statistics and topology.
/// Query cost/statistics remain those of the source query; only geometric length is recomputed.
/// Point-aligned clearance samples are sliced; otherwise query-wide samples are retained rather
/// than inventing a geometric/index correspondence. Invalid ranges return an empty path.
[[nodiscard]] Path extractPathRange(const Path& source, std::size_t first, std::size_t last);

/// Retained buffers and corridor snapshot payloads, excluding sizeof(Path) and allocator metadata.
/// Shared snapshots are conservatively charged once per span, without a deduplication allocation.
/// Saturates on overflow so resource admission never treats an oversized path as cheap.
[[nodiscard]] std::size_t pathDynamicStorageBytes(const Path& path) noexcept;
/// Capacities owned directly by Path, excluding the shared corridor snapshots they reference.
[[nodiscard]] std::size_t pathOwnedStorageBytes(const Path& path) noexcept;
/// Rebinds corridor views to shared budgeted owners without copying geometry. Equal snapshots
/// share admission across paths, caches and plans. On failure discard this private path: earlier
/// spans may already have acquired leases. No published path may be mutated concurrently.
[[nodiscard]] bool retainPathCorridors(Path& path, const RetainedMemoryBudget& budget);

} // namespace beyond_the_stars
