#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_inspection.h>

namespace beyond_the_stars::inspection_detail {

/// Shared output admission; domain adapters only supply native geometry and identities.
class Writer final {
public:
    Writer(NavigationInspection& output, const InspectionSettings& settings)
        : output_(output), settings_(settings) {}

    [[nodiscard]] bool wants(InspectionLayer layer) const noexcept {
        if (settings_.maximumPrimitives != 0
            && output_.primitives.size() >= settings_.maximumPrimitives) {
            output_.truncated |= settings_.layers & output_.available & inspectionLayer(layer);
            return false;
        }
        return settings_.maximumPrimitives != 0
               && (settings_.layers & output_.available & inspectionLayer(layer)) != 0;
    }
    bool work(InspectionLayers affected, std::size_t count = 1) noexcept {
        if (count > settings_.maximumWorkItems - output_.workItems) {
            output_.status = InspectionStatus::budgetExceeded;
            output_.truncated |= affected & settings_.layers & output_.available;
            return false;
        }
        output_.workItems += count;
        return true;
    }
    bool append(InspectionPrimitive primitive) {
        if (!wants(primitive.layer))
            return false;
        if (primitive.source == 0)
            primitive.source = output_.source;
        if (!work(inspectionLayer(primitive.layer)))
            return false;
        output_.primitives.push_back(primitive);
        return true;
    }
    bool
    box(InspectionLayer layer, Aabb bounds, std::uint64_t reference, std::uint32_t region = 0) {
        InspectionPrimitive primitive{InspectionPrimitiveKind::box, layer, {}, reference, region};
        for (std::size_t i = 0; i < primitive.points.size(); ++i)
            primitive.points[i] = {(i & 1U) != 0 ? bounds.max.x : bounds.min.x,
                                   (i & 2U) != 0 ? bounds.max.y : bounds.min.y,
                                   (i & 4U) != 0 ? bounds.max.z : bounds.min.z};
        return append(primitive);
    }

private:
    NavigationInspection& output_;
    const InspectionSettings& settings_;
};

} // namespace beyond_the_stars::inspection_detail
