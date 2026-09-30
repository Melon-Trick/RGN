#include <span>

#include <bts_editor/scene/terrain/terrain_brush.h>

#include "algorithm.h"
#include "deformation.h"

namespace bts_editor::brush_detail {
void elevate(std::span<Triangle> triangles, Vec3 center, const TerrainBrush& brush) {
    deform(triangles, center, brush.radius, [&brush](Vec3) { return brush.amount; });
}
} // namespace bts_editor::brush_detail
