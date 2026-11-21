// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/world/geometry.h>
#include <rgn/support/work_budget.h>
#include <rgn/support/source_revision.h>
#include <memory>
#include <memory_resource>
#include <span>
#include <optional>

namespace rgn {
enum class GroundUpAxis {
    positiveX,
    positiveY,
    positiveZ,
    negativeX,
    negativeY,
    negativeZ
};
// Right-handed cardinal frame; backend local Y is up. No implicit world-up,
// normalization or arbitrary-axis approximation. Units are the host's units.
struct GroundFrame {
    GroundFrame(Vec3 origin, GroundUpAxis up) noexcept : origin(origin), up(up) {}
    Vec3 origin;
    GroundUpAxis up;
    [[nodiscard]] std::optional<Vec3> toLocal(Vec3 world) const noexcept;
    [[nodiscard]] std::optional<Vec3> toWorld(Vec3 local) const noexcept;
};
struct GroundSettings {
    GroundSettings(double cellSize,
                   double cellHeight,
                   double bodyHeight,
                   double bodyRadius,
                   double maximumClimb,
                   float maximumSlopeDegrees,
                   float maximumContourErrorCells,
                   int maximumEdgeLengthCells,
                   int minimumRegionAreaCells,
                   int mergeRegionAreaCells,
                   int maximumVerticesPerPolygon,
                   double maximumInputError) noexcept;
    double cellSize, cellHeight, bodyHeight, bodyRadius, maximumClimb;
    float maximumSlopeDegrees, maximumContourErrorCells;
    int maximumEdgeLengthCells, minimumRegionAreaCells, mergeRegionAreaCells,
        maximumVerticesPerPolygon;
    // Maximum component error of the double -> local float -> world conversion.
    // Does not include voxel/contour discretization or unknown host physics.
    // Imported local topology checks local -> world -> local against this bound,
    // without a float conversion or a claim about geometric/body clearance.
    double maximumInputError;
    [[nodiscard]] bool valid() const noexcept;
};
struct GroundBuildLimits {
    GroundBuildLimits(std::size_t temporaryBytes,
                      std::size_t retainedBytes,
                      std::size_t cells) noexcept
        : maximumTemporaryBytes(temporaryBytes), maximumRetainedBytes(retainedBytes),
          maximumCells(cells) {}
    std::size_t maximumTemporaryBytes, maximumRetainedBytes, maximumCells;
};
struct GroundBuildInput {
    // Borrowed only during synchronous build; winding defines the surface normal.
    // Vertices must lie inside localBounds in the declared frame. No implicit clipping.
    std::span<const Triangle> triangles;
    GroundFrame frame;
    Aabb localBounds;
    // Covers geometry, frame and effective profile/build semantics; caller-owned identity.
    SourceRevision revision;
};
struct GroundCorner {
    std::uint32_t vertex;
    std::optional<std::uint32_t> neighbor;
};
struct GroundPolygon {
    std::size_t firstCorner, cornerCount;
    Vec3 center;
};
// Immutable, owned topology. Vertices and polygon centers use the declared
// LOCAL frame in double; origin is never added into retained coordinates.
// Bounds/clearance are discretized by Recast;
// polygon adjacency is not a certificate of continuous body motion. No tile
// stitching, point projection, detail mesh or host movement is implied.
class GroundMesh {
public:
    virtual ~GroundMesh() = default;
    virtual std::span<const Vec3> vertices() const noexcept = 0;
    virtual std::span<const GroundPolygon> polygons() const noexcept = 0;
    virtual std::span<const GroundCorner> corners() const noexcept = 0;
    virtual GroundFrame frame() const noexcept = 0;
    // Rasterized meshes report effective backend cell spacing and preserved
    // physical requests (height/radius round up in voxels, climb down).
    // Imported meshes preserve the host's declared settings without voxelization.
    virtual GroundSettings settings() const noexcept = 0;
    virtual SourceRevision revision() const noexcept = 0;
};
struct GroundCorridorSurface {
    const GroundMesh* mesh;
    double maximumProjectionDistance;
};
// Host topology, borrowed only through import. Spans need not be packed/disjoint;
// directed adjacency is allowed. No rasterization or physical certification.
struct GroundTopologyInput {
    std::span<const Vec3> vertices;
    std::span<const GroundPolygon> polygons;
    std::span<const GroundCorner> corners;
    GroundFrame frame;
    GroundSettings settings;
    SourceRevision revision;
};
struct GroundImportLimits {
    std::size_t maximumVertices, maximumPolygons, maximumCorners, maximumRetainedBytes;
};
enum class GroundImportStatus {
    imported,
    empty,
    invalidInput,
    invalidSettings,
    precisionLoss,
    numericRange,
    workLimit,
    vertexLimit,
    polygonLimit,
    cornerLimit,
    retainedMemoryLimit,
    allocationFailure,
    resourceFailure
};
enum class GroundImportIssue {
    none,
    revision,
    frame,
    settings,
    vertex,
    polygon,
    corner,
    edge
};
struct GroundImportStatistics {
    std::uint64_t work{};
    std::size_t retainedBytes{}, peakRetainedBytes{}, controlBytes{};
};
struct GroundImportResult {
    GroundImportStatus status;
    GroundImportIssue issue;
    std::optional<std::size_t> element;
    std::unique_ptr<GroundMesh> mesh;
    GroundImportStatistics statistics;
};
// Validates structure and owns one exact local-double copy. No clipping, index
// rewriting, OGC/convexity/manifold check or inference about body clearance.
// Upstream outlives the result and must not throw during deallocation.
[[nodiscard]] GroundImportResult importGroundMesh(const GroundTopologyInput&,
                                                  GroundImportLimits,
                                                  WorkBudget&,
                                                  std::pmr::memory_resource&);
enum class GroundBuildStatus {
    built,
    empty,
    invalidInput,
    invalidSettings,
    precisionLoss,
    numericRange,
    workLimit,
    cellLimit,
    temporaryMemoryLimit,
    retainedMemoryLimit,
    allocationFailure,
    resourceFailure,
    backendFailure,
    reentrant
};
struct GroundBuildStatistics {
    std::uint64_t work{};
    std::size_t peakTemporaryBytes{}, retainedBytes{}, peakRetainedBytes{}, controlBytes{};
    int cellsX{}, cellsZ{}, heightVoxels{}, radiusVoxels{}, climbVoxels{};
    bool topologyReused{};
};
struct GroundBuildResult {
    GroundBuildStatus status;
    std::unique_ptr<GroundMesh> mesh;
    GroundBuildStatistics statistics;
};
// Substitutable synchronous builders return an unpublished candidate or typed
// refusal. No source mutation/IO/retry. Owner-thread, no reentrant backend build.
// Budget/resource live through build; resource also outlives the returned mesh.
// Dynamic requested bytes have separate temporary/retained quotas. Fixed result
// control uses ordinary allocation, reported separately, not process RSS.
// Upstream deallocation must not throw; other allocation exceptions become
// resourceFailure. Backend diagnostics refuse, rather than publish partial data.
class GroundBuilder {
public:
    virtual ~GroundBuilder() = default;
    virtual GroundBuildResult build(const GroundBuildInput&,
                                    const GroundSettings&,
                                    GroundBuildLimits,
                                    WorkBudget&,
                                    std::pmr::memory_resource&) const = 0;
};
class RecastGroundBuilder final : public GroundBuilder {
public:
    // Fixed topology and mesh controls outside the caller's PMR.
    static std::size_t controlBytes() noexcept;
    GroundBuildResult build(const GroundBuildInput&,
                            const GroundSettings&,
                            GroundBuildLimits,
                            WorkBudget&,
                            std::pmr::memory_resource&) const override;
    // One optional resident from this builder and the same upstream resource.
    // Exact validated local input permits sharing topology, with a new frame
    // and revision. Each result reports the retained topology it can access.
    // The ordinary build does not retain a reuse witness. Under a different
    // floating-point environment, use the ordinary build.
    GroundBuildResult buildWithTopologyReuse(const GroundBuildInput&,
                                             const GroundSettings&,
                                             GroundBuildLimits,
                                             WorkBudget&,
                                             std::pmr::memory_resource&,
                                             const GroundMesh* resident) const;
};
} // namespace rgn
