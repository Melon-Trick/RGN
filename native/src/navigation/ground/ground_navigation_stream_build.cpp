#include <beyond_the_stars/navigation/geometry/triangle_soup.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_stream_build.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_stream_partition.h>

#include <cstddef>
#include <exception>
#include <memory>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace beyond_the_stars::ground::streaming_detail {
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

TileBuild buildTile(const TileInput& tile, const GroundBuildSettings& settings) {
    auto provider = std::make_shared<GroundNavigationProvider>();
    const GroundBuildResult result =
        provider->build(TriangleSoup(tile.triangles), tile.buildBounds, settings);
    if (result)
        return {TileBuildStatus::ready, std::move(provider), false};
    if (result.status == GroundBuildStatus::emptySurface)
        return {TileBuildStatus::empty, {}, false};
    return {};
}

std::vector<TileBuild> buildTiles(std::span<const TileInput> tiles,
                                  const GroundBuildSettings& initialSettings,
                                  const GroundBuildSettings* fallbackSettings) {
    std::vector<TileBuild> results(tiles.size());
    const auto buildAt = [&](std::size_t index) {
        try {
            results[index] = buildTile(tiles[index], initialSettings);
            if (results[index].status == TileBuildStatus::ready) {
                results[index].requiresRefinement = fallbackSettings != nullptr;
            } else if (fallbackSettings) {
                results[index] = buildTile(tiles[index], *fallbackSettings);
            }
        } catch (...) {
            results[index] = {};
        }
    };
    parallelForTiles(tiles.size(), {}, buildAt);
    return results;
}

std::string diagnoseTileBuildFailure(const TileInput& tile,
                                     const GroundBuildSettings& initialSettings,
                                     const GroundBuildSettings* fallbackSettings) {
    const auto attempt = [&](const GroundBuildSettings& settings) {
        GroundNavigationProvider provider;
        return provider.build(TriangleSoup(tile.triangles), tile.buildBounds, settings);
    };
    try {
        GroundBuildResult result = attempt(initialSettings);
        if (!result && fallbackSettings)
            result = attempt(*fallbackSettings);
        return "Ground tile (" + std::to_string(tile.coordinate.x) + ", "
               + std::to_string(tile.coordinate.y)
               + ") failed: status=" + buildStatusName(result.status)
               + ", triangles=" + std::to_string(tile.triangles.size())
               + ", message=" + (result.message.empty() ? "none" : result.message);
    } catch (const std::exception& failure) {
        return "Ground tile (" + std::to_string(tile.coordinate.x) + ", "
               + std::to_string(tile.coordinate.y) + ") threw while building: " + failure.what();
    } catch (...) {
        return "Ground tile (" + std::to_string(tile.coordinate.x) + ", "
               + std::to_string(tile.coordinate.y) + ") threw an unknown build failure";
    }
}

} // namespace beyond_the_stars::ground::streaming_detail
