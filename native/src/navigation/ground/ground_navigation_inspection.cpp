#include <beyond_the_stars/navigation/foundation/inspection_writer.h>
#include <beyond_the_stars/navigation/foundation/navigation_inspection.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_state.h>
#include <beyond_the_stars/navigation/ground/ground_query_capabilities.h>
#include <beyond_the_stars/planning/core/query_capabilities.h>

#include <cstddef>
#include <cstdint>
#include <ground_query_mesh.h>

namespace beyond_the_stars {

QueryCapabilities GroundNavigationProvider::queryCapabilities() const noexcept {
    return navigation_detail::groundQueryCapabilities();
}

NavigationInspection GroundNavigationProvider::inspect(const InspectionSettings& settings) const {
    NavigationInspection result;
    result.domain = domain();
    result.supported = allInspectionLayers;
    if (!settings.valid()) {
        result.status = InspectionStatus::invalidRequest;
        return result;
    }
    if (!valid())
        return result;
    const auto& state = *implementation_;
    result.status = InspectionStatus::success;
    result.source = state.source;
    result.revision = revision();
    result.available = result.supported;
    if (state.settings.maximumInspectionCells == 0)
        result.available &= ~inspectionLayer(InspectionLayer::occupiedCells);
    if (state.inspectionCellsTruncated)
        result.truncated |= settings.layers & inspectionLayer(InspectionLayer::occupiedCells);
    if (settings.maximumPrimitives == 0)
        return result;
    inspection_detail::Writer writer(result, settings);
    // Read immutable tiles directly, without a full debug snapshot, corridor copy or region map.
    const auto& mesh = *state.mesh;
    const auto point = [](const float* value) { return Vec3{value[0], value[2], value[1]}; };
    const auto meshLayers = settings.layers & ~inspectionLayer(InspectionLayer::occupiedCells);
    if (meshLayers != 0) {
        for (int index = 0; index < mesh.getMaxTiles(); ++index) {
            if (!writer.work(settings.layers))
                return result;
            const auto* tile = mesh.getTile(index);
            if (!tile || !tile->header)
                continue;
            if (writer.wants(InspectionLayer::partitions)
                && !writer.box(InspectionLayer::partitions,
                               {point(tile->header->bmin), point(tile->header->bmax)},
                               static_cast<std::uint64_t>(index) + 1))
                return result;
            if (writer.wants(InspectionLayer::links)) {
                for (int linkIndex = 0; linkIndex < tile->header->offMeshConCount; ++linkIndex) {
                    const auto& link = tile->offMeshCons[linkIndex];
                    if (!writer.append({InspectionPrimitiveKind::line,
                                        InspectionLayer::links,
                                        {point(link.pos), point(link.pos + 3)},
                                        link.userId,
                                        0}))
                        return result;
                }
            }
            for (const auto layer : {InspectionLayer::surface, InspectionLayer::regions}) {
                if (!writer.wants(layer))
                    continue;
                for (int polygonIndex = 0; polygonIndex < tile->header->offMeshBase;
                     ++polygonIndex) {
                    if (!writer.work(settings.layers))
                        return result;
                    const auto& polygon = tile->polys[polygonIndex];
                    if (polygon.getType() != BTS_GROUND_QUERY_POLYTYPE_GROUND)
                        continue;
                    const auto& detail = tile->detailMeshes[polygonIndex];
                    const auto reference = mesh.getPolyRefBase(tile)
                                           | static_cast<btsGroundQueryPolyRef>(polygonIndex);
                    const auto region =
                        static_cast<std::size_t>(polygonIndex) < state.polygonRegions.size()
                            ? state.polygonRegions[static_cast<std::size_t>(polygonIndex)]
                            : 0;
                    const auto vertex = [&](unsigned char local) {
                        return point(local < polygon.vertCount
                                         ? tile->verts
                                               + static_cast<std::size_t>(polygon.verts[local]) * 3
                                         : tile->detailVerts
                                               + (static_cast<std::size_t>(detail.vertBase) + local
                                                  - polygon.vertCount)
                                                     * 3);
                    };
                    for (std::size_t triangleIndex = 0; triangleIndex < detail.triCount;
                         ++triangleIndex) {
                        const auto* triangle =
                            tile->detailTris + (detail.triBase + triangleIndex) * 4;
                        if (!writer.append(
                                {InspectionPrimitiveKind::triangle,
                                 layer,
                                 {vertex(triangle[0]), vertex(triangle[1]), vertex(triangle[2])},
                                 reference,
                                 static_cast<std::uint32_t>(region)}))
                            return result;
                    }
                }
            }
        }
    }
    if (writer.wants(InspectionLayer::links)) {
        for (const auto& link : state.rejectedLinks)
            if (!writer.append({InspectionPrimitiveKind::line,
                                InspectionLayer::links,
                                {link.start, link.end},
                                link.identifier,
                                0}))
                return result;
    }
    if (writer.wants(InspectionLayer::occupiedCells)) {
        std::uint64_t reference{};
        for (const auto& cell : state.inspectionCells)
            if (!writer.box(InspectionLayer::occupiedCells, cell, ++reference))
                break;
    }
    return result;
}

} // namespace beyond_the_stars
