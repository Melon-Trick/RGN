#pragma once

#include <rgn/navigation/configuration/navigation_defaults.h>
#include <rgn/planning/core/i_navigation_provider.h>
#include <rgn/world/geometry/geometry_provider.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace rgn {

class RetainedMemoryBudget;
struct NavigationCorridorSnapshot;
namespace query_detail {
class QueryPolicyInvocation;
}

namespace ground::routing_detail {
struct GraphAccess;
}

namespace ground::portal_detail {
struct SurfaceAccess;
}
namespace ground::detail {
struct QueryWork;
}

/// Region construction algorithm selected for a ground navigation build.
enum class GroundRegionPartitioning : std::uint32_t {
    /// Highest-quality watershed regions; requires a distance field.
    watershed,
    /// Fast, non-overlapping regions suited to regular voxel and tiled worlds.
    monotone,
    /// Non-overlapping height layers suited to vertically stacked surfaces.
    layers,
};

/// Rasterization, agent and polygonization policy for ground navigation.
struct GroundBuildSettings {
    float cellSize{configuration::defaults::ground::raster::cellSize};
    float cellHeight{configuration::defaults::ground::raster::cellHeight};
    float maximumWalkableSlopeDegrees{
        configuration::defaults::ground::raster::maximumWalkableSlopeDegrees};
    float agentHeight{configuration::defaults::ground::agent::height};
    float agentRadius{configuration::defaults::ground::agent::radius};
    /// Greatest vertical discontinuity traversable while remaining on the ground mesh.
    float maximumClimb{configuration::defaults::ground::traversal::maximumClimb};
    /// Greatest upward discontinuity eligible for an automatically generated jump link.
    float maximumJumpRise{configuration::defaults::ground::traversal::maximumJumpRise};
    /// Maximum horizontal endpoint separation for generated jump links.
    float maximumJumpDistance{configuration::defaults::ground::traversal::maximumJumpDistance};
    /// Greatest downward discontinuity eligible for an automatically generated fall link.
    float maximumFallDistance{configuration::defaults::ground::traversal::maximumFallDistance};
    float maximumEdgeLength{configuration::defaults::ground::polygonization::maximumEdgeLength};
    float maximumEdgeError{configuration::defaults::ground::polygonization::maximumEdgeError};
    int minimumRegionSize{configuration::defaults::ground::polygonization::minimumRegionSize};
    int mergedRegionSize{configuration::defaults::ground::polygonization::mergedRegionSize};
    GroundRegionPartitioning regionPartitioning{GroundRegionPartitioning::watershed};
    int maximumVerticesPerPolygon{
        configuration::defaults::ground::polygonization::maximumVerticesPerPolygon};
    float detailSampleDistance{configuration::defaults::ground::detail::sampleDistance};
    float detailSampleMaximumError{configuration::defaults::ground::detail::sampleMaximumError};
    int spanMergeThreshold{configuration::defaults::ground::raster::spanMergeThreshold};
    std::size_t maximumTriangles{configuration::defaults::ground::budget::maximumTriangles};
    std::size_t maximumCellCount{configuration::defaults::ground::budget::maximumCellCount};
    std::size_t maximumPathPolygons{configuration::defaults::ground::budget::maximumPathPolygons};
    std::size_t maximumStraightPathPoints{
        configuration::defaults::ground::budget::maximumStraightPathPoints};
    /// Hard cap for generated point-to-point jump and fall links. Zero disables generation.
    std::size_t maximumGeneratedLinks{
        configuration::defaults::ground::budget::maximumGeneratedLinks};
    /// Candidate expansion ratio before final projection, clustering and deduplication.
    std::size_t candidateLinkOversampling{
        configuration::defaults::ground::budget::candidateOversampling};
    /// Absolute cap for generated traversal candidates, independent of accepted-link capacity.
    std::size_t maximumCandidateLinks{
        configuration::defaults::ground::budget::maximumCandidateLinks};
    /// Maximum rejected traversal links retained for renderer and failure-report diagnostics.
    std::size_t maximumRejectedLinkDiagnostics{
        configuration::defaults::ground::diagnostics::maximumRejectedLinks};
    /// Optional retained raster spans for inspection. Zero disables capture; excess is reported.
    std::size_t maximumInspectionCells{};

    [[nodiscard]] bool valid() const noexcept;
};

/// Outcome of ground-field and navigation-mesh construction.
enum class GroundBuildStatus {
    success,
    /// Valid geometry produced no walkable polygon for this agent and build configuration.
    emptySurface,
    invalidInput,
    budgetExceeded,
    allocationFailure,
    rasterizationFailure,
    navigationMeshFailure,
};

/// Per-stage construction durations retained with a built provider.
struct GroundBuildTimings {
    std::uint64_t geometryNanoseconds{};
    std::uint64_t rasterizationNanoseconds{};
    std::uint64_t regionsNanoseconds{};
    std::uint64_t contoursNanoseconds{};
    std::uint64_t polygonMeshNanoseconds{};
    std::uint64_t detailMeshNanoseconds{};
    std::uint64_t linksNanoseconds{};
    std::uint64_t navigationDataNanoseconds{};
    std::uint64_t totalNanoseconds{};
};

/// Observable rasterization and polygonization summary.
struct GroundField {
    Aabb bounds{};
    int width{};
    int depth{};
    std::size_t triangleCount{};
    std::size_t walkableTriangleCount{};
    std::size_t spanCount{};
    std::size_t polygonCount{};
    std::size_t generatedLinkCount{};
    GroundBuildTimings timings;
};

/// Ground build outcome, field statistics and diagnostic message.
struct GroundBuildResult {
    GroundBuildStatus status{GroundBuildStatus::invalidInput};
    GroundField field{};
    std::string message;
    [[nodiscard]] explicit operator bool() const noexcept {
        return status == GroundBuildStatus::success;
    }
};

/// Last ground-query stage represented by a debug snapshot.
enum class GroundDebugQueryState : std::uint32_t {
    none,
    startProjectionFailed,
    goalProjectionFailed,
    corridorFailed,
    corridorPartial,
    budgetExceeded,
    pathExtractionFailed,
    success,
};

/// Exact operation that prevented a polygon corridor from becoming an executable surface path.
enum class GroundPathExtractionFailure : std::uint32_t {
    none,
    straightPathQuery,
    straightPathPartial,
    straightPathPointBudget,
    emptyStraightPath,
    unresolvedOffMeshConnection,
    offMeshEndpointExtraction,
    traversalEnvelope,
    surfaceProjection,
    verticalDiscontinuity,
    outputPointBudget,
};

/// One RGN Ground Query tile exposed without leaking RGN Ground Query types through the public API.
struct GroundDebugTile {
    Aabb bounds{};
    int gridX{};
    int gridY{};
    int layer{};
    std::size_t firstPolygon{};
    std::size_t polygonCount{};
};

/// One baked navigation polygon and its relationship to the last query.
struct GroundDebugPolygon {
    std::array<Vec3, 6> vertices{};
    std::size_t vertexCount{};
    std::uint64_t reference{};
    std::uint32_t area{};
    bool explored{};
    bool corridor{};
    bool start{};
    bool goal{};
    bool frontier{};
    /// Source polygonization region; zero means unassigned (local to the baked provider).
    std::uint32_t region{};
};

/// One generated off-mesh traversal link.
struct GroundDebugLink {
    Vec3 start{};
    Vec3 end{};
    float radius{};
    std::uint32_t identifier{};
    bool bidirectional{};
    bool corridor{};
    bool startAttached{};
    bool endAttached{};
};

/// Immutable renderer/tooling view of the baked ground mesh and last query attempt.
struct GroundDebugSnapshot {
    GroundDebugQueryState queryState{GroundDebugQueryState::none};
    GroundPathExtractionFailure extractionFailure{GroundPathExtractionFailure::none};
    Vec3 queryStart{};
    Vec3 queryGoal{};
    Vec3 projectedStart{};
    Vec3 projectedGoal{};
    bool hasProjectedStart{};
    bool hasProjectedGoal{};
    std::size_t corridorPolygonCount{};
    std::vector<GroundDebugTile> tiles;
    std::vector<GroundDebugPolygon> polygons;
    std::vector<GroundDebugLink> links;
};

/// Stateless ground rasterization utility for build tooling.
class GroundNavigation final {
public:
    /// Rasterizes @p geometry inside @p bounds using defensive budgets.
    [[nodiscard]] GroundBuildResult rasterize(const GeometryProvider& geometry,
                                              Aabb bounds,
                                              const GroundBuildSettings& settings = {}) const;
};

/// Queryable ground navigation provider backed by a polygon mesh.
class GroundNavigationProvider final : public INavigationProvider {
public:
    [[nodiscard]] QueryCapabilities queryCapabilities() const noexcept override;
    [[nodiscard]] std::uint64_t revision() const noexcept override;
    [[nodiscard]] NavigationProviderGraphCapture
    captureRoutingGraph(const QueryOptions& options,
                        const NavigationIncrementalSettings& limits) const override;
    [[nodiscard]] NavigationInspection
    inspect(const InspectionSettings& settings = {}) const override;
    /// Optional shared admission for baked mesh, query pools and rejected-link payload.
    /// A replacement needs room alongside the old generation. Admission occurs before publication;
    /// build scratch, allocator overhead and subsequent query traces/results are not included.
    explicit GroundNavigationProvider(std::shared_ptr<RetainedMemoryBudget> retainedBudget = {});
    ~GroundNavigationProvider() override;
    GroundNavigationProvider(GroundNavigationProvider&&) noexcept;
    GroundNavigationProvider& operator=(GroundNavigationProvider&&) noexcept;
    GroundNavigationProvider(const GroundNavigationProvider&) = delete;
    GroundNavigationProvider& operator=(const GroundNavigationProvider&) = delete;

    [[nodiscard]] GroundBuildResult
    build(const GeometryProvider& geometry, Aabb bounds, const GroundBuildSettings& settings = {});
    [[nodiscard]] NavDomain domain() const noexcept override {
        return navigation_domains::ground;
    }
    [[nodiscard]] bool valid() const noexcept override;
    [[nodiscard]] Aabb bounds() const noexcept override {
        return field().bounds;
    }
    /// Finds a corridor and returns cell-scale samples projected onto its detailed ground surface.
    /// Explicit off-mesh traversals remain discrete so host adapters can execute them as actions.
    /// Path::topology owns only the selected polygons and their exact detail triangulation;
    /// a later query or provider rebuild cannot overwrite this evidence.
    /// Distinct funnel anchors are retained even below interior sample spacing;
    /// an insufficient point budget refuses rather than discarding an anchor.
    [[nodiscard]] PathResult
    findPath(Vec3 start, Vec3 goal, const QueryOptions& options = {}) const override;
    [[nodiscard]] PathEstimate
    estimatePath(Vec3 start, Vec3 goal, const QueryOptions& options = {}) const override;
    [[nodiscard]] const GroundField& field() const noexcept;
    /// Captures bounded baked-mesh geometry plus the most recent query trace for renderers/tools.
    [[nodiscard]] GroundDebugSnapshot debugSnapshot() const;
    /// Opt-in immutable detail geometry for all ground polygons, excluding off-mesh links.
    /// O(V+T+P) allocation/copy, bounded by the baked mesh; keep the provider immutable
    /// during capture. Reuses canonical corridor extraction and survives provider rebuilds.
    [[nodiscard]] std::shared_ptr<const NavigationCorridorSnapshot> debugSurface() const;

private:
    friend struct ground::portal_detail::SurfaceAccess;
    friend struct ground::routing_detail::GraphAccess;
    [[nodiscard]] PathResult findPathInternal(Vec3 start,
                                              Vec3 goal,
                                              const QueryOptions& options,
                                              PathEstimate* estimate) const;
    [[nodiscard]] PathResult findPathImpl(Vec3 start,
                                          Vec3 goal,
                                          const QueryOptions& options,
                                          PathEstimate* estimate,
                                          query_detail::QueryPolicyInvocation* host,
                                          ground::detail::QueryWork* work = nullptr) const;
    struct Implementation;
    std::shared_ptr<RetainedMemoryBudget> retainedBudget_;
    std::shared_ptr<Implementation> implementation_;
};

} // namespace rgn
