#pragma once

#include <beyond_the_stars/navigation/geometry/geometry_provider.h>
#include <beyond_the_stars/navigation/providers/i_navigation_provider.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace beyond_the_stars {

/// Rasterization, agent and polygonization policy for ground navigation.
struct GroundBuildSettings {
    float cellSize{0.3F};
    float cellHeight{0.2F};
    float maximumWalkableSlopeDegrees{45.0F};
    float agentHeight{2.0F};
    float agentRadius{0.5F};
    /// Greatest vertical discontinuity traversable while remaining on the ground mesh.
    float maximumClimb{0.5F};
    /// Greatest upward discontinuity eligible for an automatically generated jump link.
    float maximumJumpRise{0.5F};
    /// Maximum horizontal endpoint separation for generated jump links.
    float maximumJumpDistance{1.5F};
    /// Greatest downward discontinuity eligible for an automatically generated fall link.
    float maximumFallDistance{0.5F};
    float maximumEdgeLength{12.0F};
    float maximumEdgeError{1.3F};
    int minimumRegionSize{8};
    int mergedRegionSize{20};
    int maximumVerticesPerPolygon{6};
    float detailSampleDistance{6.0F};
    float detailSampleMaximumError{1.0F};
    int spanMergeThreshold{1};
    std::size_t maximumTriangles{5'000'000};
    std::size_t maximumCellCount{16'777'216};
    std::size_t maximumPathPolygons{2'048};
    std::size_t maximumStraightPathPoints{512};
    /// Hard cap for generated point-to-point jump and fall links. Zero disables generation.
    std::size_t maximumGeneratedLinks{0};

    [[nodiscard]] bool valid() const noexcept;
};

/// Outcome of ground-field and navigation-mesh construction.
enum class GroundBuildStatus {
    success,
    invalidInput,
    budgetExceeded,
    allocationFailure,
    rasterizationFailure,
    navigationMeshFailure,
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

/// One BTS Ground Query tile exposed without leaking BTS Ground Query types through the public API.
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
    GroundNavigationProvider();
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
    [[nodiscard]] PathResult
    findPath(Vec3 start, Vec3 goal, const QueryOptions& options = {}) const override;
    [[nodiscard]] const GroundField& field() const noexcept;
    /// Captures bounded baked-mesh geometry plus the most recent query trace for renderers/tools.
    [[nodiscard]] GroundDebugSnapshot debugSnapshot() const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};

} // namespace beyond_the_stars
