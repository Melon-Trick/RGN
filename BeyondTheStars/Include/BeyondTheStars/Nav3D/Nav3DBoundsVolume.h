#pragma once

#include <BeyondTheStars/Nav3D/Nav3DVolumeNavigationData.h>

#include <string>

namespace beyond_the_stars {

class Nav3DBoundsVolume final {
public:
    Nav3DBoundsVolume() = default;
    Nav3DBoundsVolume(Aabb bounds, Nav3DSettings settings = {}, std::string label = {});

    [[nodiscard]] const Aabb& bounds() const noexcept { return bounds_; }
    [[nodiscard]] const Nav3DSettings& settings() const noexcept { return settings_; }
    [[nodiscard]] const std::string& label() const noexcept { return label_; }
    [[nodiscard]] bool enabled() const noexcept { return enabled_; }
    void setEnabled(bool enabled) noexcept { enabled_ = enabled; }
    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] PartitionedGenerationResult generate(
        const GeometryProvider& geometry) const;

private:
    Aabb bounds_{};
    Nav3DSettings settings_{};
    std::string label_;
    bool enabled_{true};
};

} // namespace beyond_the_stars
