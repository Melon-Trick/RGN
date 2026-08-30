#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/raycasting/navigation_raycaster.h>
#include <beyond_the_stars/navigation/tactical/navigation_tactical_data_converter.h>
#include <beyond_the_stars/navigation/volume/volume.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <unordered_set>
#include <utility>
#include <vector>

namespace beyond_the_stars {
namespace {
bool eraseBox(std::unordered_set<Int3, Int3Hash>& free, Int3 first, Int3 last) {
    for (std::int32_t z = first.z; z <= last.z; ++z)
        for (std::int32_t y = first.y; y <= last.y; ++y)
            for (std::int32_t x = first.x; x <= last.x; ++x)
                if (!free.contains({x, y, z}))
                    return false;
    for (std::int32_t z = first.z; z <= last.z; ++z)
        for (std::int32_t y = first.y; y <= last.y; ++y)
            for (std::int32_t x = first.x; x <= last.x; ++x)
                free.erase({x, y, z});
    return true;
}

bool boxAvailable(const std::unordered_set<Int3, Int3Hash>& free, Int3 first, Int3 last) {
    for (std::int32_t z = first.z; z <= last.z; ++z)
        for (std::int32_t y = first.y; y <= last.y; ++y)
            for (std::int32_t x = first.x; x <= last.x; ++x)
                if (!free.contains({x, y, z}))
                    return false;
    return true;
}

float separation(const Aabb& lhs, const Aabb& rhs) {
    const float x = std::max({lhs.min.x - rhs.max.x, rhs.min.x - lhs.max.x, 0.0F});
    const float y = std::max({lhs.min.y - rhs.max.y, rhs.min.y - lhs.max.y, 0.0F});
    const float z = std::max({lhs.min.z - rhs.max.z, rhs.min.z - lhs.max.z, 0.0F});
    return std::sqrt(x * x + y * y + z * z);
}
} // namespace

TacticalBuildResult
NavigationTacticalDataConverter::build(const Volume& volume,
                                       const TacticalBuildSettings& settings) const {
    if (settings.maximumEnumeratedVoxels == 0 || settings.maximumRegions == 0
        || settings.maximumVisibilityPairs == 0)
        return {TacticalBuildStatus::invalidSettings, {}, "tactical budgets must be non-zero"};
    const std::uint64_t revision = volume.revision();
    const SvoStats stats = volume.stats();
    if (stats.voxelCount > settings.maximumEnumeratedVoxels)
        return {TacticalBuildStatus::budgetExceeded,
                {},
                "volume exceeds explicit tactical enumeration budget"};

    std::unordered_set<Int3, Int3Hash> free;
    free.reserve(static_cast<std::size_t>(
        stats.voxelCount - std::min<std::uint64_t>(stats.voxelCount, stats.occupiedVoxelCount)));
    const Int3 dimensions = volume.dimensions();
    for (std::int32_t z = 0; z < dimensions.z; ++z)
        for (std::int32_t y = 0; y < dimensions.y; ++y)
            for (std::int32_t x = 0; x < dimensions.x; ++x)
                if (volume.traversable({x, y, z}))
                    free.insert({x, y, z});

    TacticalData data{volume.id(), revision, {}};
    while (!free.empty()) {
        const auto firstIterator =
            std::min_element(free.begin(), free.end(), [](Int3 lhs, Int3 rhs) {
                if (lhs.z != rhs.z)
                    return lhs.z < rhs.z;
                if (lhs.y != rhs.y)
                    return lhs.y < rhs.y;
                return lhs.x < rhs.x;
            });
        if (firstIterator == free.end())
            break;
        const Int3 first = *firstIterator;
        Int3 last = first;
        while (boxAvailable(free, first, {last.x + 1, last.y, last.z}))
            ++last.x;
        while (boxAvailable(free, first, {last.x, last.y + 1, last.z}))
            ++last.y;
        while (boxAvailable(free, first, {last.x, last.y, last.z + 1}))
            ++last.z;
        eraseBox(free, first, last);
        const Aabb bounds{volume.voxelBounds(first).min, volume.voxelBounds(last).max};
        const std::size_t count = static_cast<std::size_t>(last.x - first.x + 1)
                                  * static_cast<std::size_t>(last.y - first.y + 1)
                                  * static_cast<std::size_t>(last.z - first.z + 1);
        data.regions.push_back({static_cast<std::uint32_t>(data.regions.size()),
                                bounds,
                                bounds.center(),
                                count,
                                {},
                                {}});
    }

    if (data.regions.size() > settings.maximumRegions) {
        std::vector<TacticalRegion> selected;
        selected.reserve(settings.maximumRegions);
        auto largest = std::max_element(
            data.regions.begin(), data.regions.end(), [](const auto& a, const auto& b) {
                return a.voxelCount < b.voxelCount;
            });
        selected.push_back(*largest);
        while (selected.size() < settings.maximumRegions) {
            const TacticalRegion* best{};
            float bestScore{-1.0F};
            for (const auto& region : data.regions) {
                if (std::any_of(selected.begin(), selected.end(), [&](const auto& value) {
                        return value.id == region.id;
                    }))
                    continue;
                float nearest = std::numeric_limits<float>::infinity();
                for (const auto& value : selected)
                    nearest = std::min(nearest, distance(region.center, value.center));
                const float score = nearest * std::cbrt(static_cast<float>(region.voxelCount));
                if (score > bestScore) {
                    bestScore = score;
                    best = &region;
                }
            }
            if (!best)
                break;
            selected.push_back(*best);
        }
        data.regions = std::move(selected);
        for (std::size_t index = 0; index < data.regions.size(); ++index)
            data.regions[index].id = static_cast<std::uint32_t>(index);
    }

    const std::size_t pairCount =
        data.regions.size() < 2 ? 0 : data.regions.size() * (data.regions.size() - 1) / 2;
    if (settings.buildVisibility && pairCount > settings.maximumVisibilityPairs)
        return {TacticalBuildStatus::budgetExceeded,
                {},
                "region visibility exceeds explicit pair budget"};
    const float adjacencyTolerance = volume.voxelSize() * 1.01F;
    for (std::size_t first = 0; first < data.regions.size(); ++first)
        for (std::size_t second = first + 1; second < data.regions.size(); ++second) {
            if (separation(data.regions[first].bounds, data.regions[second].bounds)
                <= adjacencyTolerance) {
                data.regions[first].adjacent.push_back(data.regions[second].id);
                data.regions[second].adjacent.push_back(data.regions[first].id);
            }
            if (settings.buildVisibility
                && Raycaster::lineOfSight(
                    volume, data.regions[first].center, data.regions[second].center)) {
                data.regions[first].visible.push_back(data.regions[second].id);
                data.regions[second].visible.push_back(data.regions[first].id);
            }
        }
    if (volume.revision() != revision)
        return {TacticalBuildStatus::staleVolume, {}, "volume changed during tactical build"};
    return {TacticalBuildStatus::success, std::move(data), {}};
}

} // namespace beyond_the_stars
