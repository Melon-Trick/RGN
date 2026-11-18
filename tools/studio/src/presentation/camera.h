// Adapted from former Studio orbit camera; licenses/LEGACY_MIT_LICENSE.
#pragma once
#include <rgn/world/geometry.h>
#include <array>
#include <optional>

namespace rgn::studio {
using Matrix = std::array<float, 16>;
struct CameraSettings {
    double yaw, pitch, fieldOfView, nearPlane, farPlane, frameMargin;
    bool valid() const noexcept;
};
struct CameraMatrices {
    Matrix view, projection;
    Vec3 origin;
};
// Y-up, column-major, right handed. Only local coordinates cross into float.
// Projection follows OpenGL [-1,1] depth; Sokol GL consumes that convention.
class Camera {
public:
    explicit Camera(CameraSettings settings) : settings_(settings) {}
    bool frame(const Aabb&, double aspect) noexcept;
    bool setAngles(double yaw, double pitch) noexcept;
    std::optional<CameraMatrices> matrices(double aspect) const noexcept;
    std::optional<CameraMatrices>
    playerMatrices(double aspect, Vec3 eye, Vec3 forward) const noexcept;
    const CameraSettings& settings() const noexcept {
        return settings_;
    }
    Vec3 target() const noexcept {
        return target_;
    }
    double distance() const noexcept {
        return distance_;
    }

private:
    CameraSettings settings_;
    Vec3 target_{};
    double distance_{};
};
std::optional<std::array<float, 3>> renderPosition(Vec3 world, Vec3 origin) noexcept;
} // namespace rgn::studio
