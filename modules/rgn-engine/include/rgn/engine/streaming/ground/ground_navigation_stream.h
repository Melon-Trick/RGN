#pragma once

#include <rgn/navigation/configuration/navigation_defaults.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/planning/core/i_navigation_provider.h>
#include <rgn/world/geometry/geometry_provider.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>

namespace rgn {

/// Spatial partitioning, defensive budgets and progressive refinement policy for Ground streaming.
struct GroundStreamingSettings {
    float tileSize{configuration::defaults::ground::streaming::tileSize};
    /// Minimum capture border. With generated links, synchronize expands it to cover jump reach
    /// plus both endpoint raster supports at coarse resolution. Tile/reference/cell budgets apply
    /// to that effective border; a budget refusal preserves the previous publication.
    float tileBorder{configuration::defaults::ground::streaming::tileBorder};
    float coarseCellScale{configuration::defaults::ground::streaming::coarseCellScale};
    std::size_t maximumTiles{configuration::defaults::ground::streaming::maximumTiles};
    std::size_t maximumInputTriangles{
        configuration::defaults::ground::streaming::maximumInputTriangles};
    std::size_t maximumTriangleReferences{
        configuration::defaults::ground::streaming::maximumTriangleReferences};
    bool asynchronousRefinement{true};

    [[nodiscard]] bool valid() const noexcept;
};

enum class GroundStreamingStatus {
    success,
    invalidInput,
    budgetExceeded,
    buildFailed,
    publicationFailed,
};

/// Deterministic summary of one geometry synchronization pass.
struct GroundStreamingUpdate {
    GroundStreamingStatus status{GroundStreamingStatus::invalidInput};
    std::uint64_t revision{};
    std::size_t inputTriangleCount{};
    std::size_t activeTileCount{};
    std::size_t unchangedTileCount{};
    std::size_t rebuiltTileCount{};
    std::size_t removedTileCount{};
    std::size_t pendingRefinementCount{};
    std::uint64_t partitionNanoseconds{};
    std::uint64_t coarseBuildNanoseconds{};
    std::uint64_t publicationNanoseconds{};
    std::uint64_t totalNanoseconds{};
    std::string message;

    [[nodiscard]] explicit operator bool() const noexcept {
        return status == GroundStreamingStatus::success;
    }
};

/// Current published data and refinement outcome, independent of the last synchronize() result.
struct GroundStreamingState {
    std::uint64_t revision{};
    std::size_t activeTileCount{};
    std::size_t coarseTileCount{};
    /// Inputs in an unfinished refinement batch, not a count of remaining build operations.
    std::size_t pendingRefinementCount{};
    GroundStreamingStatus refinementStatus{GroundStreamingStatus::success};
};

/// Persistent tiled Ground provider with local invalidation and atomic coarse-to-fine publication.
///
/// The host supplies authoritative geometry snapshots only. The stream owns tile partitioning,
/// border duplication, content hashing, dirty detection, portal topology and background refinement.
///
/// @par Strategy and invariants
/// synchronize() hashes and rebuilds only changed tiles, prepares replacements privately and
/// publishes a coherent provider revision. Unchanged tiles and routes must remain stable. Every
/// published seam must have valid reciprocal portal connectivity before it becomes queryable.
///
/// @par Resource and failure policy
/// GroundStreamingSettings bounds tiles, source triangles and triangle references. Budget failure
/// is explicit and cannot publish a partial topology. Coarse data may be published before optional
/// refinement, but readers must always observe a complete revision.
class GroundNavigationStream final : public INavigationProvider {
public:
    [[nodiscard]] QueryCapabilities queryCapabilities() const noexcept override;
    [[nodiscard]] NavigationInspection
    inspect(const InspectionSettings& settings = {}) const override;
    /// Shares baked-payload admission across tiles, refinements and still-live old generations.
    /// Does not include partition/build scratch or stream graph/query-result allocations.
    explicit GroundNavigationStream(std::shared_ptr<RetainedMemoryBudget> retainedBudget = {});
    ~GroundNavigationStream() override;
    GroundNavigationStream(const GroundNavigationStream&) = delete;
    GroundNavigationStream& operator=(const GroundNavigationStream&) = delete;
    GroundNavigationStream(GroundNavigationStream&&) noexcept;
    GroundNavigationStream& operator=(GroundNavigationStream&&) noexcept;

    /// Captures build/streaming policy values before invoking geometry callbacks. Callback edits
    /// to the caller's settings affect a later synchronization, never this candidate/publication.
    /// Tile reuse also requires identical build bounds, including the vertical raster range;
    /// a changed authoritative range invalidates affected captures, not unrelated retained tiles.
    /// The first successful publication fixes a planar raster origin at authoritativeBounds.min.
    /// Later partial captures and each resolution retain that origin; vertical bounds stay explicit.
    /// Outward cell enclosure consumes the existing tile/reference/cell quotas without raising them.
    [[nodiscard]] GroundStreamingUpdate
    synchronize(const GeometryProvider& geometry,
                Aabb authoritativeBounds,
                const GroundBuildSettings& buildSettings = {},
                const GroundStreamingSettings& streamingSettings = {}) const;
    void waitForRefinement() const;
    [[nodiscard]] std::size_t pendingRefinementCount() const noexcept;
    /// Last refinement outcome (success before any job). Read after pending reaches zero or wait.
    /// Failure retains the complete coarse graph and permits a later synchronize to retry.
    [[nodiscard]] GroundStreamingStatus lastRefinementStatus() const noexcept;
    /// O(1), allocation-free snapshot under the publication lock; does not wait for the job.
    /// Active data remains usable when refinementStatus reports failure. Pending > 0 means the
    /// batch is not finished; coarseTileCount describes the currently published resolution.
    [[nodiscard]] GroundStreamingState state() const noexcept;
    [[nodiscard]] std::uint64_t revision() const noexcept override;

    [[nodiscard]] NavDomain domain() const noexcept override {
        return navigation_domains::ground;
    }
    [[nodiscard]] bool valid() const noexcept override;
    [[nodiscard]] Aabb bounds() const noexcept override;
    [[nodiscard]] PathResult
    findPath(Vec3 start, Vec3 goal, const QueryOptions& options = {}) const override;
    [[nodiscard]] GroundField field() const;
    [[nodiscard]] GroundDebugSnapshot debugSnapshot() const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};

} // namespace rgn
