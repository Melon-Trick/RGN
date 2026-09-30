#pragma once
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <span>

#include <bts_editor/scene/terrain/terrain_brush.h>

namespace bts_editor::brush_detail {
using beyond_the_stars::Triangle;
using beyond_the_stars::Vec3;
/// Mutate admitted geometry synchronously; never retain inputs. The facade validates
/// brush parameters. Each strategy owns its temporary preparation; allocation errors
/// propagate. Shared deformation preserves topology, x/y and radial weighting.
using Algorithm = void (*)(std::span<Triangle>, Vec3, const TerrainBrush&);
[[nodiscard]] Algorithm algorithm(BrushOperation operation) noexcept;
void elevate(std::span<Triangle> triangles, Vec3 center, const TerrainBrush& brush);
void flatten(std::span<Triangle> triangles, Vec3 center, const TerrainBrush& brush);
void smooth(std::span<Triangle> triangles, Vec3 center, const TerrainBrush& brush);
} // namespace bts_editor::brush_detail
