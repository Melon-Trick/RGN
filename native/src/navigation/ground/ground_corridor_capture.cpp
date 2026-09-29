#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/ground/ground_corridor_capture.h>
#include <beyond_the_stars/planning/core/navigation_corridor.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <ground_query_mesh.h>
#include <ground_query_status.h>
#include <memory>
#include <span>

namespace beyond_the_stars::ground::detail {

std::shared_ptr<const NavigationCorridorSnapshot>
captureCorridor(const btsGroundQueryNavMesh& mesh,
                std::uint64_t source,
                float verticalResolution,
                std::span<const btsGroundQueryPolyRef> references) {
    auto result = std::make_shared<NavigationCorridorSnapshot>();
    result->domain = navigation_domains::ground;
    result->source = source;
    // Ground publishes a new immutable source for every rebuild; its provider revision
    // is that same identity. Keep query-policy and captured-corridor provenance aligned.
    result->revision = source;
    result->bakedVerticalResolution = verticalResolution;
    result->cells.reserve(references.size());
    std::size_t vertexCount{};
    std::size_t triangleCount{};
    // Preflight two contiguous buffers; detail count is bounded by the built cell representation.
    for (const auto reference : references) {
        const btsGroundQueryMeshTile* tile{};
        const btsGroundQueryPoly* polygon{};
        if (btsGroundQueryStatusFailed(mesh.getTileAndPolyByRef(reference, &tile, &polygon)))
            return {};
        if (result->cells.empty()) {
            result->bakedAgentRadius = tile->header->walkableRadius;
            result->bakedAgentHeight = tile->header->walkableHeight;
        } else {
            result->bakedAgentRadius =
                std::min(result->bakedAgentRadius, tile->header->walkableRadius);
            result->bakedAgentHeight =
                std::min(result->bakedAgentHeight, tile->header->walkableHeight);
        }
        const bool transition = polygon->getType() == BTS_GROUND_QUERY_POLYTYPE_OFFMESH_CONNECTION;
        const auto index = static_cast<std::size_t>(polygon - tile->polys);
        if (!transition && index >= static_cast<std::size_t>(tile->header->detailMeshCount))
            return {};
        const auto extraVertices = transition ? 0U : tile->detailMeshes[index].vertCount;
        const auto triangles = transition ? 0U : tile->detailMeshes[index].triCount;
        const auto vertices = static_cast<std::size_t>(polygon->vertCount) + extraVertices;
        if (vertices > result->vertices.max_size() - vertexCount
            || triangles > result->triangles.max_size() - triangleCount)
            return {};
        result->cells.push_back({reference,
                                 vertexCount,
                                 polygon->vertCount,
                                 vertices,
                                 triangleCount,
                                 triangles,
                                 transition});
        vertexCount += vertices;
        triangleCount += triangles;
    }
    result->vertices.reserve(vertexCount);
    result->triangles.reserve(triangleCount);
    for (const auto& cell : result->cells) {
        const btsGroundQueryMeshTile* tile{};
        const btsGroundQueryPoly* polygon{};
        // The value was widened from the same kernel reference during preflight above.
        if (btsGroundQueryStatusFailed(mesh.getTileAndPolyByRef(
                static_cast<btsGroundQueryPolyRef>(cell.reference), &tile, &polygon)))
            return {};
        for (std::size_t index = 0; index < polygon->vertCount; ++index) {
            const float* vertex = &tile->verts[static_cast<std::size_t>(polygon->verts[index]) * 3];
            result->vertices.push_back({vertex[0], vertex[2], vertex[1]});
        }
        if (cell.transition)
            continue;
        const auto& detail = tile->detailMeshes[polygon - tile->polys];
        for (std::size_t index = 0; index < detail.vertCount; ++index) {
            const float* vertex = &tile->detailVerts[(detail.vertBase + index) * 3];
            result->vertices.push_back({vertex[0], vertex[2], vertex[1]});
        }
        for (std::size_t index = 0; index < detail.triCount; ++index) {
            const unsigned char* triangle = &tile->detailTris[(detail.triBase + index) * 4];
            result->triangles.push_back({cell.firstVertex + triangle[0],
                                         cell.firstVertex + triangle[1],
                                         cell.firstVertex + triangle[2]});
        }
    }
    return result->valid() ? result : nullptr;
}

} // namespace beyond_the_stars::ground::detail
