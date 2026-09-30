#include <span>

#include <bts_editor/scene/terrain/terrain_brush.h>

#include "algorithm.h"
#include "deformation.h"

namespace bts_editor::brush_detail {
void flatten(std::span<Triangle> triangles, Vec3 center, const TerrainBrush& brush) {
    deform(triangles, center, brush.radius, [&brush](Vec3 point) {
        return approach(point.z, brush.targetHeight, brush.amount);
    });
}
} // namespace bts_editor::brush_detail
