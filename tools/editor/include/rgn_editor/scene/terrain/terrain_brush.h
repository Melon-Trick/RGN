#pragma once
#include <rgn/navigation/foundation/navigation_types.h>

#include <span>
namespace rgn_editor {
enum class BrushOperation {
    elevate,
    flatten,
    smooth,
    count
};
struct TerrainBrush {
    float radius{3}, amount{1}, targetHeight{};
    BrushOperation operation{BrushOperation::elevate};
};
void applyTerrainBrush(std::span<rgn::Triangle> triangles,
                       rgn::Vec3 center,
                       const TerrainBrush& brush);
} // namespace rgn_editor
