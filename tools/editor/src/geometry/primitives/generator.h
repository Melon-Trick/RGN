#pragma once
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <vector>

#include <bts_editor/geometry/scene_object.h>
namespace bts_editor::scene_geometry {
using beyond_the_stars::Vec3;
using Geometry = std::vector<beyond_the_stars::Triangle>;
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
} // namespace bts_editor::scene_geometry
