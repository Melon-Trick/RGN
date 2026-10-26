#include <rgn/engine/streaming/ground/ground_navigation_stream_build.h>
#include <rgn/engine/streaming/ground/ground_navigation_stream_partition.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/world/geometry/geometry_provider.h>

#include <cstddef>
#include <exception>
#include <functional>
#include <memory>
#include <new>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace rgn::engine::ground_streaming_detail {
namespace {

// Borrow the shared capture only for synchronous provider preparation. Each resolution
// sees its own bounds; coarse-only triangles cannot consume the fine triangle quota.
// O(n) filtered visits, O(1) adapter storage; a complete capture exposes its contiguous
// capability in O(1), retaining the old provider preallocation path. The caller proves
// completeness from its fine reference count and enclosing selected bounds. No copy or
// allocation in this adapter; provider capture, visitor costs, builds and reclamation
// are excluded. This preserves an existing capability, not an asymptotic build gain.
// Source survives the synchronous build().
class RasterGeometry final : public GeometryProvider {
public:
    RasterGeometry(std::span<const Triangle> triangles, Aabb bounds, bool complete)
        : triangles_(triangles), bounds_(bounds), complete_(complete) {}
    std::span<const Triangle> contiguousTriangles() const noexcept override {
        return complete_ ? triangles_ : std::span<const Triangle>{};
    }
    void forEachTriangle(const std::function<void(const Triangle&)>& visit) const override {
        for (const auto& triangle : triangles_)
            if (triangle.bounds().intersects(bounds_))
                visit(triangle);
    }
private:
    std::span<const Triangle> triangles_;
    Aabb bounds_;
    bool complete_;
};

const char* buildStatusName(GroundBuildStatus status) noexcept {
    switch (status) {
        case GroundBuildStatus::success:
            return "success";
        case GroundBuildStatus::emptySurface:
            return "empty-surface";
        case GroundBuildStatus::invalidInput:
            return "invalid-input";
        case GroundBuildStatus::budgetExceeded:
            return "budget-exceeded";
        case GroundBuildStatus::allocationFailure:
            return "allocation-failure";
        case GroundBuildStatus::rasterizationFailure:
            return "rasterization-failure";
        case GroundBuildStatus::navigationMeshFailure:
            return "navigation-mesh-failure";
    }
    return "unknown";
}

} // namespace

TileBuild buildTile(const TileInput& tile,
                    const GroundBuildSettings& settings,
                    const std::shared_ptr<RetainedMemoryBudget>& retainedBudget) {
    if (settings.cellSize != tile.detailed.cellSize && settings.cellSize != tile.initial.cellSize)
        return {TileBuildStatus::failed, {}, false, GroundBuildStatus::invalidInput,
                "Ground tile build requires a prepared resolution", {}};
    const TileRaster& raster = settings.cellSize == tile.detailed.cellSize ? tile.detailed
                                                                         : tile.initial;
    if (raster.status == GroundBuildStatus::emptySurface) {
        // Even a structurally empty grid consumes its source grant. Preserve the
        // provider's triangle quota before returning without heightfield allocation.
        std::size_t count{};
        for (const auto& triangle : tile.triangles)
            if (triangle.bounds().intersects(raster.bounds) && ++count > settings.maximumTriangles)
                return {TileBuildStatus::failed, {}, false, GroundBuildStatus::budgetExceeded,
                        "Ground triangle budget exceeded before empty raster", {}};
        return {TileBuildStatus::empty, {}, false, GroundBuildStatus::emptySurface, {}, {}};
    }
    if (raster.status != GroundBuildStatus::success)
        return {TileBuildStatus::failed, {}, false, raster.status,
                "Ground raster bounds could not be prepared under the requested policy", {}};
    auto provider = std::make_shared<GroundNavigationProvider>(retainedBudget);
    const bool complete = tile.detailedTriangleCount == tile.triangles.size()
                          && raster.bounds.contains(tile.detailed.bounds.min)
                          && raster.bounds.contains(tile.detailed.bounds.max);
    const RasterGeometry geometry(tile.triangles, raster.bounds, complete);
    GroundBuildResult result = provider->build(geometry, raster.bounds, settings);
    if (result)
        return {
            TileBuildStatus::ready, std::move(provider), false, GroundBuildStatus::success, {}, {}};
    if (result.status == GroundBuildStatus::emptySurface)
        return {TileBuildStatus::empty, {}, false, GroundBuildStatus::emptySurface, {}, {}};
    return {TileBuildStatus::failed, {}, false, result.status, std::move(result.message), {}};
}

std::vector<TileBuild> buildTiles(std::span<const TileInput> tiles,
                                  const GroundBuildSettings& initialSettings,
                                  const GroundBuildSettings* fallbackSettings,
                                  const std::shared_ptr<RetainedMemoryBudget>& retainedBudget) {
    std::vector<TileBuild> results(tiles.size());
    const auto buildAt = [&](std::size_t index) {
        try {
            results[index] = buildTile(tiles[index], initialSettings, retainedBudget);
            if (results[index].status == TileBuildStatus::ready) {
                results[index].requiresRefinement = fallbackSettings != nullptr;
            } else if (fallbackSettings) {
                results[index] = buildTile(tiles[index], *fallbackSettings, retainedBudget);
            }
        } catch (const std::bad_alloc&) {
            results[index] = {};
            results[index].failureStatus = GroundBuildStatus::allocationFailure;
            results[index].failureException = std::current_exception();
        } catch (...) {
            results[index] = {};
            results[index].failureException = std::current_exception();
        }
    };
    parallelForTiles(tiles.size(), {}, buildAt);
    return results;
}

std::string diagnoseTileBuildFailure(const TileInput& tile, const TileBuild& failure) {
    const auto describe = [&](std::string_view message) {
        std::string result = "Ground tile (" + std::to_string(tile.coordinate.x) + ", "
                             + std::to_string(tile.coordinate.y) + ") failed: status="
                             + buildStatusName(failure.failureStatus) + ", triangles="
                             + std::to_string(tile.triangles.size()) + ", message=";
        result.append(message.empty() ? std::string_view{"none"} : message);
        return result;
    };
    if (failure.failureException) {
        try {
            std::rethrow_exception(failure.failureException);
        } catch (const std::exception& exception) {
            return describe(exception.what()); // Format while the caught exception is alive.
        } catch (...) {
            return describe("unknown build exception");
        }
    }
    return describe(failure.failureMessage);
}

} // namespace rgn::engine::ground_streaming_detail
