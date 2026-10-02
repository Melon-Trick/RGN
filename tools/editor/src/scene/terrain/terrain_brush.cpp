#include <rgn/navigation/foundation/navigation_types.h>

#include <cmath>
#include <span>
#include <stdexcept>

#include <rgn_editor/scene/terrain/terrain_brush.h>

#include "brush/algorithm.h"

namespace rgn_editor {
void applyTerrainBrush(std::span<rgn::Triangle> triangles,
                       rgn::Vec3 center,
                       const TerrainBrush& brush) {
    const auto selected = brush_detail::algorithm(brush.operation);
    if (!center.finite() || !std::isfinite(brush.radius) || brush.radius <= 0
        || !std::isfinite(brush.amount) || !std::isfinite(brush.targetHeight) || !selected)
        throw std::runtime_error("Pinceau invalide");
    selected(triangles, center, brush);
}
} // namespace rgn_editor
