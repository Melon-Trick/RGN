#include <beyond_the_stars/navigation/foundation/navigation_inspection.h>

#include <vector>

#include <bts_editor/region_mesh.h>

namespace bts_editor {
std::vector<RegionTriangle>
captureRegions(const beyond_the_stars::NavigationInspection& inspection) {
    std::vector<RegionTriangle> result;
    for (const auto& primitive : inspection.primitives) {
        if (primitive.layer == beyond_the_stars::InspectionLayer::regions
            && primitive.kind == beyond_the_stars::InspectionPrimitiveKind::triangle)
            result.push_back({{primitive.points[0], primitive.points[1], primitive.points[2]},
                              primitive.region});
    }
    return result;
}
} // namespace bts_editor
