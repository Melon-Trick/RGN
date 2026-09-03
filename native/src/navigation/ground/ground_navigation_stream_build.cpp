#include <beyond_the_stars/navigation/geometry/triangle_soup.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_stream_build.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_stream_partition.h>

#include <cstddef>
#include <memory>
#include <span>
#include <vector>

namespace beyond_the_stars::ground::streaming_detail {

std::shared_ptr<GroundNavigationProvider> buildTile(const TileInput& tile,
                                                    const GroundBuildSettings& settings) {
    auto provider = std::make_shared<GroundNavigationProvider>();
    if (!provider->build(TriangleSoup(tile.triangles), tile.buildBounds, settings))
        return {};
    return provider;
}

std::vector<std::shared_ptr<GroundNavigationProvider>>
buildTiles(std::span<const TileInput> tiles,
           const GroundBuildSettings& initialSettings,
           const GroundBuildSettings* fallbackSettings) {
    std::vector<std::shared_ptr<GroundNavigationProvider>> providers(tiles.size());
    const auto buildAt = [&](std::size_t index) {
        try {
            providers[index] = buildTile(tiles[index], initialSettings);
            if (!providers[index] && fallbackSettings)
                providers[index] = buildTile(tiles[index], *fallbackSettings);
        } catch (...) {
            providers[index].reset();
        }
    };
    parallelForTiles(tiles.size(), {}, buildAt);
    return providers;
}

} // namespace beyond_the_stars::ground::streaming_detail
