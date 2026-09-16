#include <beyond_the_stars/engine/streaming/ground/ground_navigation_stream.h>
#include <beyond_the_stars/engine/streaming/ground/ground_navigation_stream_partition.h>
#include <beyond_the_stars/engine/streaming/ground/ground_navigation_stream_state.h>
#include <beyond_the_stars/navigation/foundation/navigation_inspection.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/navigation/ground/ground_query_capabilities.h>
#include <beyond_the_stars/planning/core/query_capabilities.h>

#include <algorithm>
#include <cstddef>
#include <memory>
#include <mutex>
#include <utility>
#include <vector>

namespace beyond_the_stars {

QueryCapabilities GroundNavigationStream::queryCapabilities() const noexcept {
    return navigation_detail::groundQueryCapabilities();
}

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
        const auto count = implementation_->tiles.size();
        if (count > settings.maximumWorkItems
            || count > settings.maximumScratchBytes / sizeof(decltype(tiles)::value_type)) {
            result.status = InspectionStatus::budgetExceeded;
            result.truncated = settings.layers;
            return result;
        }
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
    result.workItems = tiles.size();
    for (const auto& [coordinate, provider] : tiles) {
        if (!provider)
            continue;
        auto request = settings;
        request.maximumWorkItems = settings.maximumWorkItems - result.workItems;
        request.maximumPrimitives = settings.maximumPrimitives == 0
                                        ? 0
                                        : settings.maximumPrimitives - result.primitives.size();
        auto part = provider->inspect(request);
        result.available |= part.available;
        result.truncated |= part.truncated;
        result.workItems += part.workItems;
        if (part.status == InspectionStatus::budgetExceeded)
            result.status = part.status;
        // Geometry was admitted by the child with this aggregate's remaining output/work quota.
        result.primitives.insert(
            result.primitives.end(), part.primitives.begin(), part.primitives.end());
        if (settings.maximumPrimitives != 0 && request.maximumPrimitives == 0)
            result.truncated |= settings.layers & part.available;
    }
    return result;
}

} // namespace beyond_the_stars
