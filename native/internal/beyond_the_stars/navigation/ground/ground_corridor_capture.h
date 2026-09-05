#pragma once

#include <beyond_the_stars/navigation/pathfinding/core/navigation_corridor.h>

#include <cstdint>
#include <ground_query_mesh.h>
#include <memory>
#include <span>

namespace beyond_the_stars::ground::detail {

/// Copies only the selected corridor, including its detail triangles and explicit link cells.
/// No debug trace, mutable query object or borrowed mesh pointer survives publication.
[[nodiscard]] std::shared_ptr<const NavigationCorridorSnapshot>
captureCorridor(const btsGroundQueryNavMesh& mesh,
                std::uint64_t source,
                float verticalResolution,
                std::span<const btsGroundQueryPolyRef> references);

} // namespace beyond_the_stars::ground::detail
