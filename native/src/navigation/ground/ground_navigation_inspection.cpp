#include <beyond_the_stars/navigation/foundation/navigation_inspection.h>
#include <cstddef>
#include <cstdint>
#include <beyond_the_stars/navigation/foundation/inspection_writer.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_state.h>
#include <beyond_the_stars/planning/core/navigation_corridor.h>

#include <unordered_map>

namespace beyond_the_stars {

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
    result.status = InspectionStatus::success;
    result.source = implementation_->source;
    result.revision = revision();
    result.available = result.supported;
    if (implementation_->settings.maximumInspectionCells == 0)
        result.available &= ~inspectionLayer(InspectionLayer::occupiedCells);
    if (implementation_->inspectionCellsTruncated)
        result.truncated |= settings.layers & inspectionLayer(InspectionLayer::occupiedCells);
    inspection_detail::Writer writer(result, settings);
    const auto captureCells = [&]() {
        if (writer.wants(InspectionLayer::occupiedCells)) {
            std::uint64_t reference{};
            for (const auto& cell : implementation_->inspectionCells) {
                if (!writer.box(InspectionLayer::occupiedCells, cell, ++reference))
                    break;
            }
        }
    };
    const auto meshLayers =
        inspectionLayer(InspectionLayer::surface) | inspectionLayer(InspectionLayer::regions)
        | inspectionLayer(InspectionLayer::partitions) | inspectionLayer(InspectionLayer::links);
    if (settings.maximumPrimitives == 0 || (settings.layers & meshLayers) == 0) {
        captureCells();
        return result;
    }
    const auto debug = debugSnapshot();
    if (writer.wants(InspectionLayer::partitions)) {
        std::uint64_t reference{};
        for (const auto& tile : debug.tiles) {
            if (!writer.box(InspectionLayer::partitions, tile.bounds, ++reference))
                break;
        }
    }
    if (writer.wants(InspectionLayer::links)) {
        for (const auto& link : debug.links) {
            if (!writer.append({InspectionPrimitiveKind::line,
                                InspectionLayer::links,
                                {link.start, link.end},
                                link.identifier,
                                0}))
                break;
        }
    }
    if (!writer.wants(InspectionLayer::surface) && !writer.wants(InspectionLayer::regions)) {
        captureCells();
        return result;
    }
    const auto surface = debugSurface();
    if (!surface) {
        captureCells();
        return result;
    }
    std::unordered_map<std::uint64_t, std::uint32_t> regions;
    for (const auto& polygon : debug.polygons)
        regions.emplace(polygon.reference, polygon.region);
    for (const auto layer : {InspectionLayer::surface, InspectionLayer::regions}) {
        if (!writer.wants(layer))
            continue;
        bool full{};
        for (const auto& cell : surface->cells) {
            for (std::size_t i = 0; i < cell.triangleCount; ++i) {
                const auto& triangle = surface->triangles[cell.firstTriangle + i];
                if (!writer.append({InspectionPrimitiveKind::triangle,
                                    layer,
                                    {surface->vertices[triangle[0]],
                                     surface->vertices[triangle[1]],
                                     surface->vertices[triangle[2]]},
                                    cell.reference,
                                    regions.at(cell.reference)})) {
                    full = true;
                    break;
                }
            }
            if (full)
                break;
        }
    }
    captureCells();
    return result;
}

} // namespace beyond_the_stars
