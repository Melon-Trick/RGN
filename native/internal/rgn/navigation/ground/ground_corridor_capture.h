#pragma once

#include <rgn/navigation/ground/query/ground_query_mesh.h>
#include <rgn/planning/core/navigation_corridor.h>

#include <cstdint>
#include <memory>
#include <span>

namespace rgn::ground::detail {

/// Copies only the selected corridor, including its detail triangles and explicit link cells.
/// No debug trace, mutable query object or borrowed mesh pointer survives publication.
[[nodiscard]] std::shared_ptr<const NavigationCorridorSnapshot>
captureCorridor(const rgnGroundQueryNavMesh& mesh,
                std::uint64_t source,
                float verticalResolution,
                std::span<const rgnGroundQueryPolyRef> references);

} // namespace rgn::ground::detail
