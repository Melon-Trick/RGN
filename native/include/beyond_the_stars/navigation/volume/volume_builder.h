#pragma once

#include <beyond_the_stars/navigation/geometry/geometry_provider.h>
#include <beyond_the_stars/navigation/volume/volume.h>

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace beyond_the_stars {

struct StagedVolumeBuildResult {
    BuildResult lowResolution;
    BuildResult fullResolution;

    [[nodiscard]] explicit operator bool() const noexcept {
        return static_cast<bool>(lowResolution) && static_cast<bool>(fullResolution);
    }
};

struct VolumePartition {
    std::shared_ptr<Volume> volume;
    Aabb sourceBounds{};
    std::size_t index{};
    std::string label;

    [[nodiscard]] explicit operator bool() const noexcept {
        return volume != nullptr;
    }
};

struct PartitionedVolumeBuildResult {
    std::vector<VolumePartition> partitions;
    BuildError error{BuildError::none};
    std::string message;

    [[nodiscard]] explicit operator bool() const noexcept {
        return error == BuildError::none && !partitions.empty();
    }
};

class VolumeBuilder final {
public:
    [[nodiscard]] BuildResult
    build(Aabb bounds, const GeometryProvider& geometry, VolumeBuildSettings settings = {}) const;
    [[nodiscard]] BuildResult buildEmpty(Aabb bounds, VolumeBuildSettings settings = {}) const;
    [[nodiscard]] StagedVolumeBuildResult
    buildStaged(Aabb bounds,
                const GeometryProvider& geometry,
                VolumeBuildSettings fullResolutionSettings = {},
                float lowResolutionScale = 4.0F) const;
    [[nodiscard]] PartitionedVolumeBuildResult
    buildPartitioned(Aabb bounds,
                     const GeometryProvider& geometry,
                     const PartitionedVolumeBuildSettings& settings = {},
                     const std::string& labelPrefix = "partition") const;
};

} // namespace beyond_the_stars
