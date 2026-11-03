#pragma once
#include <rgn/navigation/foundation/navigation_types.h>

#include <vector>

#include <rgn_editor/geometry/scene_object.h>
namespace rgn_editor::scene_geometry {
using rgn::Vec3;
using Geometry = std::vector<rgn::Triangle>;
/// Generates owned local geometry for an admitted segment count. No world access,
/// retained inputs, callbacks or synchronization. Allocation exceptions propagate.
/// The facade owns common admission, enabled-state handling and world transformation.
using Generator = Geometry (*)(int);
[[nodiscard]] Generator generator(ObjectKind kind) noexcept;
Geometry box(int);
Geometry ramp(int);
Geometry stairs(int);
Geometry ladder(int);
Geometry column(int);
Geometry bridge(int);
void appendBox(Geometry& result, Vec3 minimum, Vec3 maximum);
} // namespace rgn_editor::scene_geometry
