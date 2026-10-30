#pragma once
#include <rgn/navigation/foundation/navigation_types.h>

#include <span>

#include <rgn_editor/scene/terrain/terrain_brush.h>

namespace rgn_editor::brush_detail {
using rgn::Triangle;
using rgn::Vec3;
/// Mutate admitted geometry synchronously; never retain inputs. The facade validates
/// brush parameters. Each strategy owns its temporary preparation; allocation errors
/// propagate. Shared deformation preserves topology, x/y and radial weighting.
using Algorithm = void (*)(std::span<Triangle>, Vec3, const TerrainBrush&);
[[nodiscard]] Algorithm algorithm(BrushOperation operation) noexcept;
void elevate(std::span<Triangle> triangles, Vec3 center, const TerrainBrush& brush);
void flatten(std::span<Triangle> triangles, Vec3 center, const TerrainBrush& brush);
void smooth(std::span<Triangle> triangles, Vec3 center, const TerrainBrush& brush);
} // namespace rgn_editor::brush_detail
