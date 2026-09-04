#pragma once

#include <beyond_the_stars/navigation/geometry/geometry_provider.h>
#include <beyond_the_stars/navigation/volume/volume.h>

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace beyond_the_stars {

/// Paired coarse and full-resolution build used for early publication/refinement.
struct StagedVolumeBuildResult {
    /// Coarse volume that can be published while full construction continues.
    BuildResult lowResolution;
    /// Final volume built with requested settings.
    BuildResult fullResolution;

    /// Returns true only when both stages succeeded.
    [[nodiscard]] explicit operator bool() const noexcept {
        return static_cast<bool>(lowResolution) && static_cast<bool>(fullResolution);
    }
};

/// One successfully built partition and its source metadata.
struct VolumePartition {
    /// Owned sparse volume.
    std::shared_ptr<Volume> volume;
    /// Portion of the original source bounds represented by the partition.
    Aabb sourceBounds{};
    /// Deterministic partition index in build output order.
    std::size_t index{};
    /// Stable diagnostic/editor label derived from the requested prefix.
    std::string label;

    /// Returns true when this partition owns a volume.
    [[nodiscard]] explicit operator bool() const noexcept {
        return volume != nullptr;
    }
};

/// All partitions or one aggregate construction failure.
struct PartitionedVolumeBuildResult {
    /// Deterministically ordered successful partitions.
    std::vector<VolumePartition> partitions;
    /// Machine-readable aggregate build status.
    BuildError error{BuildError::none};
    /// Human-readable diagnostic; not a stable machine category.
    std::string message;

    /// Returns true when at least one partition exists and no error was recorded.
    [[nodiscard]] explicit operator bool() const noexcept {
        return error == BuildError::none && !partitions.empty();
    }
};

/// Stateless facade for direct, staged and partitioned volume construction.
///
/// Builder methods do not retain geometry providers or settings. Result volumes own all navigation
/// data and may be published independently after the call returns.
///
/// @par Strategy and resource policy
/// Direct, staged and partitioned entry points share one voxelization contract. Staged construction
/// produces a complete coarse result before full detail; partitioned construction bounds each job's
/// working set. Input geometry and scratch buffers are transient and must not be duplicated per LOD
/// beyond limits declared by the corresponding settings.
class VolumeBuilder final {
public:
    /// Voxelizes @p geometry inside @p bounds at the requested resolution/budgets.
    [[nodiscard]] BuildResult
    build(Aabb bounds, const GeometryProvider& geometry, VolumeBuildSettings settings = {}) const;
    /// Constructs an empty traversable volume without enumerating geometry.
    [[nodiscard]] BuildResult buildEmpty(Aabb bounds, VolumeBuildSettings settings = {}) const;
    /// Builds coarse and full volumes. lowResolutionScale multiplies full-resolution voxel size.
    [[nodiscard]] StagedVolumeBuildResult
    buildStaged(Aabb bounds,
                const GeometryProvider& geometry,
                VolumeBuildSettings fullResolutionSettings = {},
                float lowResolutionScale = 4.0F) const;
    /// Splits oversized bounds and builds bounded partitions, potentially in parallel.
    /// @param bounds World-space source bounds to partition.
    /// @param geometry Geometry provider sampled by every partition build.
    /// @param settings Partition sizing, parallelism and volume build settings.
    /// @param labelPrefix Prefix used to derive deterministic per-partition labels.
    [[nodiscard]] PartitionedVolumeBuildResult
    buildPartitioned(Aabb bounds,
                     const GeometryProvider& geometry,
                     const PartitionedVolumeBuildSettings& settings = {},
                     const std::string& labelPrefix = "partition") const;
};

} // namespace beyond_the_stars
