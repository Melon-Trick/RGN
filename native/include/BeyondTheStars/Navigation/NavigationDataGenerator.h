#pragma once

// Transitional compatibility facade. New code uses Volume/VolumeBuilder.h.
#include <BeyondTheStars/Navigation/Volume/VolumeBuilder.h>

namespace beyond_the_stars {

class NavigationDataGenerator final {
public:
    using StagedBuildResult = StagedVolumeBuildResult;

    [[nodiscard]] BuildResult generate(
        Aabb bounds, const GeometryProvider& geometry,
        BuildSettings settings = {}) const {
        return VolumeBuilder{}.build(bounds, geometry, settings);
    }
    [[nodiscard]] BuildResult generateEmpty(
        Aabb bounds, BuildSettings settings = {}) const {
        return VolumeBuilder{}.buildEmpty(bounds, settings);
    }
    [[nodiscard]] StagedBuildResult generateStaged(
        Aabb bounds, const GeometryProvider& geometry,
        BuildSettings settings = {},
        float lowResolutionScale = 4.0F) const {
        return VolumeBuilder{}.buildStaged(
            bounds, geometry, settings, lowResolutionScale);
    }
};

} // namespace beyond_the_stars
