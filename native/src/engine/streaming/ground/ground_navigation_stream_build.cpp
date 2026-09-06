#include <beyond_the_stars/engine/streaming/ground/ground_navigation_stream_build.h>
#include <beyond_the_stars/engine/streaming/ground/ground_navigation_stream_partition.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>

#include <cstddef>
#include <exception>
#include <memory>
#include <new>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace beyond_the_stars::engine::ground_streaming_detail {
namespace {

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
    auto provider = std::make_shared<GroundNavigationProvider>(retainedBudget);
    GroundBuildResult result =
        provider->build(TriangleSoup(tile.triangles), tile.buildBounds, settings);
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

} // namespace beyond_the_stars::engine::ground_streaming_detail
