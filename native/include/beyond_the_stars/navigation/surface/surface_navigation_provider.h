#pragma once

#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/world/geometry/geometry_provider.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace beyond_the_stars {

/// Stable identifier of a triangle patch in a built surface generation.
using SurfacePatchId = std::uint64_t;

/// Outcome of surface graph construction.
enum class SurfaceBuildStatus {
    success,
    invalidInput,
    budgetExceeded,
};

/// Geometry welding, slope and work budgets for surface construction.
struct SurfaceBuildSettings {
    float maximumProjectionDistance{1.0F};
    float edgeWeldTolerance{1.0e-4F};
    float maximumNormalAngleDegrees{100.0F};
    float normalChangeCost{0.25F};
    std::size_t maximumTriangles{100'000};
    std::size_t maximumEdges{500'000};

    [[nodiscard]] bool valid() const noexcept;
};

/// Surface build outcome and published graph counts.
struct SurfaceBuildResult {
    SurfaceBuildStatus status{SurfaceBuildStatus::invalidInput};
    std::size_t patchCount{};
    std::size_t edgeCount{};
    std::string message;

    [[nodiscard]] explicit operator bool() const noexcept {
        return status == SurfaceBuildStatus::success;
    }
};

/// Read-only triangle patch metadata exposed to tools and applications.
struct SurfacePatchInfo {
    SurfacePatchId id{};
    Triangle triangle{};
    Vec3 center{};
    Vec3 normal{};
    std::size_t neighbourCount{};
    bool enabled{};
};

/// Closest point and normal on a surface patch.
struct SurfaceProjectionResult {
    SurfacePatchId patch{};
    Vec3 position{};
    Vec3 normal{};
    float distance{};
};

/// Runtime-buildable triangle-surface navigation graph.
///
/// Builds are transactional: invalid input or exhausted budgets preserve the previous generation.
///
/// @par Strategy and invariants
/// Input triangles become welded, directed surface patches whose normals constrain traversal.
/// Projection and path queries share one immutable generation; patch activation publishes a new
/// revision. Welding must never connect edges outside the configured positional/normal tolerances.
/// Welded vertices use canonical positions. Queries unfold the selected triangle strip, pull an
/// intrinsic funnel, then retain every crossed fold when lifting back to world space. This is a
/// taut point route within the selected strip, not a globally shortest geodesic or a body-clearance
/// certificate. Positive-radius requests remain explicitly unsupported. Path topology owns only
/// the selected canonical triangles and survives rebuilds/provider destruction.
/// All requests use QueryOptions::valid(). Voxel policy callbacks are explicitly rejected, not
/// ignored; this does not make voxel algorithms or kinematic constraints available on Surface.
///
/// @par Resource and failure policy
/// SurfaceBuildSettings bounds triangles and edges. A failed or budgeted build preserves the last
/// valid generation. Normal-change cost and future curve constraints belong to the agent/query
/// policy rather than host-side path rewriting.
/// Search uses O(total patches + edges) scratch; reconstruction and retained geometry use
/// O(selected patches). Funnel rescans are capped independently by
/// QueryOptions::search.maximumExpandedNodes; deadline/cancellation also apply while unfolding,
/// lifting and capturing. Exhaustion fails the query rather than publishing an incomplete route.
/// Surface regression tests cover folds, concavity, welding, rigid transforms and lifetime; the
/// Surface benchmark checks route length.
/// QueryControl::memoryBudget admits search records, frontier, backtrace, unfolded portals and
/// funnel corners before allocating, including old/new capacity overlap. Each query owns its
/// resource, sharing only the atomic ledger. Refusal returns budgetExceeded with no partial
/// output; cancellation precedes allocation. Reclamation runs outside the provider lock.
/// Returned Path/corridor allocations and graph build storage are not covered by this scratch
/// admission. Surface tests sweep pressure and retry; the benchmark checks release after queries.
class SurfaceNavigationProvider final : public INavigationProvider {
public:
    [[nodiscard]] QueryCapabilities queryCapabilities() const noexcept override;
    SurfaceNavigationProvider();
    ~SurfaceNavigationProvider() override;
    SurfaceNavigationProvider(SurfaceNavigationProvider&&) noexcept;
    SurfaceNavigationProvider& operator=(SurfaceNavigationProvider&&) noexcept;
    SurfaceNavigationProvider(const SurfaceNavigationProvider&) = delete;
    SurfaceNavigationProvider& operator=(const SurfaceNavigationProvider&) = delete;

    [[nodiscard]] SurfaceBuildResult build(const GeometryProvider& geometry,
                                           const SurfaceBuildSettings& settings = {});
    [[nodiscard]] NavDomain domain() const noexcept override {
        return navigation_domains::surface;
    }
    [[nodiscard]] bool valid() const noexcept override;
    [[nodiscard]] Aabb bounds() const noexcept override;
    [[nodiscard]] NavigationInspection
    inspect(const InspectionSettings& settings = {}) const override;
    [[nodiscard]] PathResult
    findPath(Vec3 start, Vec3 goal, const QueryOptions& options = {}) const override;

    [[nodiscard]] NavigationProviderGraphCapture
    captureRoutingGraph(const QueryOptions& options,
                        const NavigationIncrementalSettings& limits) const override;

    [[nodiscard]] std::optional<SurfaceProjectionResult>
    project(Vec3 point, float maximumDistance = -1.0F) const;
    [[nodiscard]] std::vector<std::optional<SurfaceProjectionResult>>
    projectBatch(std::span<const Vec3> points, float maximumDistance = -1.0F) const;

    bool setPatchEnabled(SurfacePatchId id, bool enabled);
    [[nodiscard]] std::size_t setPatchesEnabled(const Aabb& area, bool enabled);
    [[nodiscard]] std::optional<SurfacePatchInfo> patch(SurfacePatchId id) const;
    [[nodiscard]] std::vector<SurfacePatchInfo> patches() const;
    [[nodiscard]] std::uint64_t revision() const noexcept override;

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};

} // namespace beyond_the_stars
