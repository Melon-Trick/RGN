#pragma once
#include <optional>
#include <vector>

#include <bts_editor/runner.h>

namespace bts_editor {
inline std::optional<beyond_the_stars::InspectionLayer> nativeLayer(Layer layer) {
    using beyond_the_stars::InspectionLayer;
    switch (layer) {
        case Layer::voxels:
            return InspectionLayer::occupiedCells;
        case Layer::navmesh:
            return InspectionLayer::surface;
        case Layer::regions:
            return InspectionLayer::regions;
        case Layer::tiles:
            return InspectionLayer::partitions;
        case Layer::links:
            return InspectionLayer::links;
        default:
            return std::nullopt;
    }
}
inline std::vector<const beyond_the_stars::NavigationInspection*>
visibleInspections(const Runner& runner, const ViewOptions& view) {
    return view.selectedActorOnly
               ? std::vector<const beyond_the_stars::NavigationInspection*>{&runner.inspection(
                     view.selectedActor)}
               : runner.inspections();
}
inline bool layerAvailable(const Runner& runner, const Document& document, Layer layer) {
    if (layer == Layer::reservations || layer == Layer::flowField) {
        if (!runner.current(document))
            return false;
        for (std::size_t i = 0; i < runner.actors().size(); ++i)
            if ((!document.view.selectedActorOnly
                 || static_cast<int>(i) == document.view.selectedActor)
                && (layer == Layer::reservations
                        ? !runner.actors()[i].reservedPoints.empty()
                        : runner.actors()[i].retainedRouting
                              && runner.actors()[i].retainedRouting->field
                              && !runner.actors()[i].retainedRouting->field->entries.empty()))
                return true;
        return false;
    }
    if (const auto native = nativeLayer(layer)) {
        if (!runner.current(document))
            return false;
        for (const auto* snapshot : visibleInspections(runner, document.view))
            if ((snapshot->available & beyond_the_stars::inspectionLayer(*native)) != 0)
                return true;
        return false;
    }
    if (layer == Layer::dynamics) {
        if (!runner.current(document))
            return false;
        for (std::size_t i = 0; i < runner.actors().size(); ++i)
            if ((!document.view.selectedActorOnly
                 || static_cast<int>(i) == document.view.selectedActor)
                && runner.actors()[i].model)
                return true;
        return false;
    }
    if (layer == Layer::corridor || layer == Layer::corridorDetails) {
        if (!runner.current(document))
            return false;
        for (std::size_t i = 0; i < runner.actors().size(); ++i)
            if ((!document.view.selectedActorOnly
                 || static_cast<int>(i) == document.view.selectedActor)
                && !runner.actors()[i].route.path.topology.empty())
                return true;
        return false;
    }
    return true;
}
inline bool layerTruncated(const Runner& runner, const ViewOptions& view, Layer layer) {
    const auto native = nativeLayer(layer);
    if (!native)
        return false;
    for (const auto* snapshot : visibleInspections(runner, view))
        if ((snapshot->truncated & beyond_the_stars::inspectionLayer(*native)) != 0)
            return true;
    return false;
}
} // namespace bts_editor
