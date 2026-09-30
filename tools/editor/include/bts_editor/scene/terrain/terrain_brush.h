#pragma once
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <span>
namespace bts_editor {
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
void applyTerrainBrush(std::span<beyond_the_stars::Triangle> triangles,
                       beyond_the_stars::Vec3 center,
                       const TerrainBrush& brush);
} // namespace bts_editor
