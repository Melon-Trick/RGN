#include <beyond_the_stars/navigation/foundation/navigation_inspection.h>
#include <beyond_the_stars/engine/streaming/ground/ground_navigation_stream_partition.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <cstddef>
#include <beyond_the_stars/engine/streaming/ground/ground_navigation_stream.h>
#include <beyond_the_stars/engine/streaming/ground/ground_navigation_stream_state.h>
#include <beyond_the_stars/navigation/foundation/inspection_writer.h>

#include <algorithm>
#include <memory>
#include <mutex>
#include <utility>
#include <vector>

namespace beyond_the_stars {

NavigationInspection GroundNavigationStream::inspect(const InspectionSettings& settings) const {
    NavigationInspection result;
    result.domain = domain();
    result.supported = allInspectionLayers;
    if (!settings.valid()) {
        result.status = InspectionStatus::invalidRequest;
        return result;
    }
    if (!implementation_)
        return result;
    using Coordinate = engine::ground_streaming_detail::TileCoordinate;
    std::vector<std::pair<Coordinate, std::shared_ptr<const GroundNavigationProvider>>> tiles;
    {
        std::scoped_lock lock(implementation_->mutationMutex);
        result.revision = implementation_->publishedRevision.load();
        tiles.reserve(implementation_->tiles.size());
        for (const auto& [coordinate, record] : implementation_->tiles)
            tiles.emplace_back(coordinate, record.provider);
    }
    if (tiles.empty())
        return result;
    std::ranges::sort(tiles, [](const auto& first, const auto& second) {
        return first.first.x < second.first.x
               || (first.first.x == second.first.x && first.first.y < second.first.y);
    });
    result.status = InspectionStatus::success;
    inspection_detail::Writer writer(result, settings);
    for (const auto& [coordinate, provider] : tiles) {
        if (!provider)
            continue;
        auto request = settings;
        request.maximumPrimitives =
            settings.maximumPrimitives == 0
                ? 0
                : std::max(std::size_t{1}, settings.maximumPrimitives - result.primitives.size());
        auto part = provider->inspect(request);
        result.available |= part.available;
        result.truncated |= part.truncated;
        for (auto primitive : part.primitives)
            writer.append(primitive);
    }
    return result;
}

} // namespace beyond_the_stars
