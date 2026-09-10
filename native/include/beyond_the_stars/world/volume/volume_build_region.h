#pragma once

#include <beyond_the_stars/world/volume/volume_builder.h>

#include <string>

namespace beyond_the_stars {

/// Declarative labelled build request for one world-space region.
///
/// Regions are lightweight configuration objects that can be enabled/disabled by editors,
/// streaming policy or build pipelines without mutating their geometry/settings.
class VolumeBuildRegion final {
public:
    /// Constructs an invalid/default region until bounds are assigned through reconstruction.
    VolumeBuildRegion() = default;
    /// Constructs a region with owned settings and diagnostic label.
    /// Bounds alone implicitly describe a region using the default build settings.
    explicit(false) VolumeBuildRegion(Aabb bounds,
                                      PartitionedVolumeBuildSettings settings = {},
                                      std::string label = {});

    /// Returns source world-space bounds.
    [[nodiscard]] const Aabb& bounds() const noexcept {
        return bounds_;
    }
    /// Returns immutable partition/build settings.
    [[nodiscard]] const PartitionedVolumeBuildSettings& settings() const noexcept {
        return settings_;
    }
    /// Returns the optional editor/diagnostic label.
    [[nodiscard]] const std::string& label() const noexcept {
        return label_;
    }
    /// Returns whether build() is permitted to produce work.
    [[nodiscard]] bool enabled() const noexcept {
        return enabled_;
    }
    /// Enables or disables this build request without discarding configuration.
    void setEnabled(bool enabled) noexcept {
        enabled_ = enabled;
    }
    /// Validates bounds and all partition/build settings. Enabled state is not validity.
    [[nodiscard]] bool valid() const noexcept;
    /// Builds all partitions from @p geometry, or returns a descriptive failure result.
    /// @note Disabled regions return no build work and should normally be filtered by the caller.
    [[nodiscard]] PartitionedVolumeBuildResult build(const GeometryProvider& geometry) const;

private:
    Aabb bounds_{};
    PartitionedVolumeBuildSettings settings_{};
    std::string label_;
    bool enabled_{true};
};

} // namespace beyond_the_stars
