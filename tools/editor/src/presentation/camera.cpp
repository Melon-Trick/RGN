#include <algorithm>
#include <cmath>

#include <bts_editor/presentation/camera.h>

#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "bts_editor/geometry/scene_object.h"
namespace bts_editor {
void Camera::frame(Aabb bounds) {
    target = bounds.center();
    distance = std::max(bounds.size().length() * 1.2F, .01F);
}
Vec3 Camera::eye() const {
    return target
           + Vec3{std::cos(yaw) * std::cos(pitch), std::sin(yaw) * std::cos(pitch), std::sin(pitch)}
                 * distance;
}
void Camera::matrices(float aspect, Matrix& view, Matrix& projection) const {
    const auto origin = eye(), f = (target - origin).normalized(),
               r = beyond_the_stars::cross(f, Vec3{0, 0, 1}).normalized(),
               u = beyond_the_stars::cross(r, f);
    view = {r.x,
            u.x,
            -f.x,
            0,
            r.y,
            u.y,
            -f.y,
            0,
            r.z,
            u.z,
            -f.z,
            0,
            -beyond_the_stars::dot(r, origin),
            -beyond_the_stars::dot(u, origin),
            beyond_the_stars::dot(f, origin),
            1};
    const float nearPlane = distance * .01F, farPlane = distance * 100,
                t = 1 / std::tan(cameraFieldOfView * .5F);
    projection = {t / aspect,
                  0,
                  0,
                  0,
                  0,
                  t,
                  0,
                  0,
                  0,
                  0,
                  -(farPlane + nearPlane) / (farPlane - nearPlane),
                  -1,
                  0,
                  0,
                  -2 * farPlane * nearPlane / (farPlane - nearPlane),
                  0};
}
} // namespace bts_editor
