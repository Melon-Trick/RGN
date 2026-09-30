#pragma once
#include <bts_editor/geometry/scene_object.h>
namespace bts_editor {
using beyond_the_stars::Aabb;
using beyond_the_stars::Vec3;
/// Z-up orbit camera values. Distance is positive, aspect positive, pitch strictly
/// between poles. Owner input admission keeps these invariants; matrices are column-major.
inline constexpr float cameraFieldOfView = .8F;
struct Camera {
    Vec3 target{};
    float distance{60}, yaw{-.8F}, pitch{.8F};
    void frame(Aabb bounds);
    [[nodiscard]] Vec3 eye() const;
    void matrices(float aspect, Matrix& view, Matrix& projection) const;
};
} // namespace bts_editor
