#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_path.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>

#include <cstddef>
#include <limits>
#include <vector>

namespace beyond_the_stars {

std::size_t pathDynamicStorageBytes(const Path& path) noexcept {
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
    // Conservative per-span charge: shared snapshots may be charged more than once, never less.
    for (const auto& span : path.topology) {
        if (!span.snapshot)
            continue;
        const auto retained = span.snapshot->storageBytes();
        constexpr auto maximum = std::numeric_limits<std::size_t>::max();
        bytes = retained > maximum - bytes ? maximum : bytes + retained;
    }
    append(path.corridor);
    append(path.volumeRevisions);
    append(path.referenceFrameRevisions);
    append(path.portalTraversals);
    return bytes;
}

float pathLength(const Path& path) noexcept {
    float total{};
    for (std::size_t index = 1; index < path.points.size(); ++index)
        total += distance(path.points[index - 1].position, path.points[index].position);
    return total;
}

} // namespace beyond_the_stars
