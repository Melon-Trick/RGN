#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_path.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <cstddef>
#include <limits>
#include <utility>
#include <vector>

namespace beyond_the_stars {

bool validPathDiscontinuities(const Path& path) noexcept {
    std::size_t previousExit{};
    for (const auto& traversal : path.discontinuities) {
        if (!traversal.valid(path.points.size()) || traversal.entryPathPoint < previousExit)
            return false;
        previousExit = traversal.exitPathPoint;
    }
    return true;
}

Path extractPathRange(const Path& source, std::size_t first, std::size_t last) {
    if (first > last || last >= source.points.size() || !validPathDiscontinuities(source))
        return {};
    if (first == 0 && last + 1 == source.points.size())
        return source;
    Path result;
    result.points.assign(source.points.begin() + static_cast<std::ptrdiff_t>(first),
                         source.points.begin() + static_cast<std::ptrdiff_t>(last + 1));
    if (source.corridor.size() == source.points.size()) {
        result.corridor.assign(source.corridor.begin() + static_cast<std::ptrdiff_t>(first),
                               source.corridor.begin() + static_cast<std::ptrdiff_t>(last + 1));
    } else {
        result.corridor = source.corridor;
    }
    result.volumeRevisions = source.volumeRevisions;
    result.referenceFrameRevisions = source.referenceFrameRevisions;
    result.postProcess = source.postProcess;
    result.cost = source.cost;
    result.expandedNodes = source.expandedNodes;
    result.lineOfSightChecks = source.lineOfSightChecks;
    result.volumeRevision = source.volumeRevision;
    result.hierarchyLayer = source.hierarchyLayer;
    result.hierarchyExpandedNodes = source.hierarchyExpandedNodes;
    result.hierarchyFallback = source.hierarchyFallback;
    result.minimumClearance = source.minimumClearance;
    for (const auto& traversal : source.portalTraversals) {
        if (traversal.pathPointIndex < first || traversal.pathPointIndex > last)
            continue;
        auto clipped = traversal;
        clipped.pathPointIndex -= first;
        result.portalTraversals.push_back(clipped);
    }
    for (const auto& span : source.topology) {
        if (span.firstPathPoint > span.lastPathPoint || span.lastPathPoint < first
            || span.firstPathPoint > last)
            continue;
        if (first != last
            && std::max(span.firstPathPoint, first) == std::min(span.lastPathPoint, last))
            continue; // A neighboring provider touching one endpoint does not own this interval.
        result.topology.push_back({std::max(span.firstPathPoint, first) - first,
                                   std::min(span.lastPathPoint, last) - first,
                                   span.geometry});
    }
    for (auto traversal : source.discontinuities) {
        if (traversal.entryPathPoint < first || traversal.exitPathPoint > last)
            continue;
        traversal.entryPathPoint -= first;
        traversal.exitPathPoint -= first;
        result.discontinuities.push_back(traversal);
    }
    result.length = pathLength(result);
    return result;
}

std::size_t pathOwnedStorageBytes(const Path& path) noexcept {
    std::size_t bytes{};
    const auto append = [&]<typename T>(const std::vector<T>& values) {
        constexpr auto maximum = std::numeric_limits<std::size_t>::max();
        if (values.capacity() > (maximum - bytes) / sizeof(T))
            bytes = maximum;
        else
            bytes += values.capacity() * sizeof(T);
    };
    append(path.points);
    append(path.topology);
    append(path.corridor);
    append(path.volumeRevisions);
    append(path.referenceFrameRevisions);
    append(path.portalTraversals);
    append(path.discontinuities);
    return bytes;
}

std::size_t pathDynamicStorageBytes(const Path& path) noexcept {
    auto bytes = pathOwnedStorageBytes(path);
    // Conservative per-span charge: shared snapshots may be charged more than once, never less.
    for (const auto& span : path.topology) {
        if (!span.geometry.snapshot)
            continue;
        const auto retained = span.geometry.snapshot->storageBytes();
        constexpr auto maximum = std::numeric_limits<std::size_t>::max();
        bytes = retained > maximum - bytes ? maximum : bytes + retained;
    }
    return bytes;
}

bool retainPathCorridors(Path& path, const RetainedMemoryBudget& budget) {
    for (auto& span : path.topology) {
        if (!span.geometry.snapshot)
            continue;
        auto retained =
            budget.retainShared(span.geometry.snapshot, span.geometry.snapshot->storageBytes());
        if (!retained)
            return false;
        span.geometry.snapshot = std::move(retained);
    }
    return true;
}

float pathLength(const Path& path) noexcept {
    float total{};
    for (std::size_t index = 1; index < path.points.size(); ++index)
        total += distance(path.points[index - 1].position, path.points[index].position);
    return total;
}

} // namespace beyond_the_stars
