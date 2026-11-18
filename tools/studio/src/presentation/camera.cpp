// Adapted from former Studio orbit camera; licenses/LEGACY_MIT_LICENSE.
#include "camera.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>

namespace rgn::studio {
bool CameraSettings::valid() const noexcept {
    return std::isfinite(yaw) && std::isfinite(pitch) && std::abs(pitch) < std::numbers::pi / 2
           && std::isfinite(fieldOfView) && fieldOfView > 0 && fieldOfView < std::numbers::pi
           && std::isfinite(nearPlane) && nearPlane > 0 && std::isfinite(farPlane)
           && farPlane > nearPlane && std::isfinite(frameMargin) && frameMargin >= 1;
}
std::optional<std::array<float, 3>> renderPosition(Vec3 world, Vec3 origin) noexcept {
    const auto local = world - origin;
    if (!world.finite() || !origin.finite() || !local.finite())
        return {};
    const auto maximum = std::numeric_limits<float>::max();
    if (std::max({std::abs(local.x), std::abs(local.y), std::abs(local.z)}) > maximum)
        return {};
    return std::array{
        static_cast<float>(local.x), static_cast<float>(local.y), static_cast<float>(local.z)};
}
bool Camera::setAngles(double yaw, double pitch) noexcept {
    auto candidate = settings_;
    candidate.yaw = yaw;
    candidate.pitch = pitch;
    if (!candidate.valid())
        return false;
    settings_ = candidate;
    return true;
}
bool Camera::frame(const Aabb& box, double aspect) noexcept {
    if (!settings_.valid() || !std::isfinite(aspect) || aspect <= 0)
        return false;
    const auto radius = (box.maximum() - box.minimum()).length() / 2;
    const auto halfAngle = std::min(settings_.fieldOfView / 2,
                                    std::atan(std::tan(settings_.fieldOfView / 2) * aspect));
    const auto distance = radius / std::sin(halfAngle) * settings_.frameMargin;
    if (!std::isfinite(distance) || radius <= 0 || distance - radius <= settings_.nearPlane
        || distance + radius >= settings_.farPlane)
        return false;
    target_ = box.center();
    distance_ = distance;
    return true;
}
namespace {
std::optional<CameraMatrices> makeMatrices(
    const CameraSettings& settings, double aspect, Vec3 origin, Vec3 eye, Vec3 direction) noexcept {
    if (!settings.valid() || !std::isfinite(aspect) || aspect <= 0 || !origin.finite())
        return {};
    // O(1) arithmetic/storage, no allocations. Translation uses a local eye,
    // never subtraction of two float world positions. Matrix conversion can
    // still lose local precision; this is not a long-distance navigation proof.
    const auto forward = direction.unit();
    if (!forward)
        return {};
    const auto right = cross(*forward, Vec3{0, 1, 0}).unit();
    if (!right)
        return {};
    const auto up = cross(*right, *forward);
    const auto t = 1 / std::tan(settings.fieldOfView / 2), n = settings.nearPlane,
               f = settings.farPlane;
    const std::array<double, 16> view{right->x,
                                      up.x,
                                      -forward->x,
                                      0,
                                      right->y,
                                      up.y,
                                      -forward->y,
                                      0,
                                      right->z,
                                      up.z,
                                      -forward->z,
                                      0,
                                      -dot(*right, eye),
                                      -dot(up, eye),
                                      dot(*forward, eye),
                                      1};
    const std::array<double, 16> projection{t / aspect,
                                            0,
                                            0,
                                            0,
                                            0,
                                            t,
                                            0,
                                            0,
                                            0,
                                            0,
                                            -(f + n) / (f - n),
                                            -1,
                                            0,
                                            0,
                                            -2 * f * n / (f - n),
                                            0};
    CameraMatrices result{{}, {}, origin};
    for (std::size_t i = 0; i < view.size(); ++i) {
        if (!std::isfinite(view[i]) || !std::isfinite(projection[i])
            || std::abs(view[i]) > std::numeric_limits<float>::max()
            || std::abs(projection[i]) > std::numeric_limits<float>::max())
            return {};
        result.view[i] = static_cast<float>(view[i]);
        result.projection[i] = static_cast<float>(projection[i]);
    }
    return result;
}
} // namespace

std::optional<CameraMatrices> Camera::matrices(double aspect) const noexcept {
    if (!std::isfinite(distance_) || distance_ <= 0)
        return {};
    const auto eye = Vec3{std::cos(settings_.yaw) * std::cos(settings_.pitch),
                          std::sin(settings_.pitch),
                          std::sin(settings_.yaw) * std::cos(settings_.pitch)}
                     * distance_;
    return makeMatrices(settings_, aspect, target_, eye, eye * -1);
}
std::optional<CameraMatrices>
Camera::playerMatrices(double aspect, Vec3 eye, Vec3 forward) const noexcept {
    return makeMatrices(settings_, aspect, eye, {}, forward);
}
} // namespace rgn::studio
