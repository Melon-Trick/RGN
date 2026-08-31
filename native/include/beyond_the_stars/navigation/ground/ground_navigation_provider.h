#pragma once

#include <beyond_the_stars/navigation/geometry/geometry_provider.h>
#include <beyond_the_stars/navigation/providers/i_navigation_provider.h>

#include <cstddef>
#include <memory>
#include <string>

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
    /// Hard cap for generated point-to-point traversal links. Zero disables generation.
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

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};

} // namespace beyond_the_stars
