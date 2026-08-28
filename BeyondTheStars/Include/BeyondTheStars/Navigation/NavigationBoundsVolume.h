#pragma once

#include <BeyondTheStars/Navigation/NavigationVolumeNavigationData.h>

#include <string>

namespace beyond_the_stars {

class NavigationBoundsVolume final {
public:
    NavigationBoundsVolume() = default;
    NavigationBoundsVolume(Aabb bounds, NavigationSettings settings = {}, std::string label = {});

    [[nodiscard]] const Aabb& bounds() const noexcept { return bounds_; }
    [[nodiscard]] const NavigationSettings& settings() const noexcept { return settings_; }
    [[nodiscard]] const std::string& label() const noexcept { return label_; }
    [[nodiscard]] bool enabled() const noexcept { return enabled_; }
    void setEnabled(bool enabled) noexcept { enabled_ = enabled; }
    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] PartitionedGenerationResult generate(
        const GeometryProvider& geometry) const;

private:
    Aabb bounds_{};
    NavigationSettings settings_{};
    std::string label_;
    bool enabled_{true};
};

} // namespace beyond_the_stars
