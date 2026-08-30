#pragma once

#include <beyond_the_stars/navigation/volume/volume_builder.h>

#include <string>

namespace beyond_the_stars {

class VolumeBuildRegion final {
public:
    VolumeBuildRegion() = default;
    VolumeBuildRegion(Aabb bounds,
                      PartitionedVolumeBuildSettings settings = {},
                      std::string label = {});

    [[nodiscard]] const Aabb& bounds() const noexcept {
        return bounds_;
    }
    [[nodiscard]] const PartitionedVolumeBuildSettings& settings() const noexcept {
        return settings_;
    }
    [[nodiscard]] const std::string& label() const noexcept {
        return label_;
    }
    [[nodiscard]] bool enabled() const noexcept {
        return enabled_;
    }
    void setEnabled(bool enabled) noexcept {
        enabled_ = enabled;
    }
    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] PartitionedVolumeBuildResult build(const GeometryProvider& geometry) const;

private:
    Aabb bounds_{};
    PartitionedVolumeBuildSettings settings_{};
    std::string label_;
    bool enabled_{true};
};

} // namespace beyond_the_stars
