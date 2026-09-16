#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_corridor.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/volume_corridor_capture.h>
#include <beyond_the_stars/planning/search/path_query.h>
#include <beyond_the_stars/world/raycasting/navigation_raycaster.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <utility>

namespace beyond_the_stars::pathfinding_detail {

PathStatus captureVolumeCorridor(const Volume& volume, Path& path, const QueryOptions& options) {
    const auto maximumCells = options.postProcessing.maximumCorridorCells;
    if (maximumCells == 0 || path.empty())
        return PathStatus::invalidRequest;
    const auto revision = volume.revision();
    if (path.volumeRevision != revision)
        return PathStatus::staleVolume;
    auto snapshot = std::make_shared<NavigationCorridorSnapshot>();
    snapshot->domain = navigation_domains::volume;
    snapshot->source = volume.id();
    snapshot->revision = revision;
    snapshot->geometry = NavigationCorridorGeometry::volume;
    std::optional<Int3> previous;
    const auto append = [&](Int3 voxel) {
        if (previous && *previous == voxel)
            return true;
        if (snapshot->cells.size() >= maximumCells)
            return false;
        const auto bounds = volume.voxelBounds(voxel);
        const auto firstVertex = snapshot->vertices.size();
        const auto firstTriangle = snapshot->triangles.size();
        for (unsigned int corner = 0; corner < 8; ++corner)
            snapshot->vertices.push_back({(corner & 1U) ? bounds.max.x : bounds.min.x,
                                          (corner & 2U) ? bounds.max.y : bounds.min.y,
                                          (corner & 4U) ? bounds.max.z : bounds.min.z});
        constexpr std::array<std::array<std::size_t, 3>, 12> faces{{{0, 2, 3},
                                                                    {0, 3, 1},
                                                                    {4, 5, 7},
                                                                    {4, 7, 6},
                                                                    {0, 1, 5},
                                                                    {0, 5, 4},
                                                                    {2, 6, 7},
                                                                    {2, 7, 3},
                                                                    {0, 4, 6},
                                                                    {0, 6, 2},
                                                                    {1, 3, 7},
                                                                    {1, 7, 5}}};
        for (const auto& face : faces)
            snapshot->triangles.push_back(
                {firstVertex + face[0], firstVertex + face[1], firstVertex + face[2]});
        const auto size = volume.dimensions();
        const auto reference =
            1U + static_cast<std::uint64_t>(voxel.x)
            + static_cast<std::uint64_t>(size.x)
                  * (static_cast<std::uint64_t>(voxel.y)
                     + static_cast<std::uint64_t>(size.y) * static_cast<std::uint64_t>(voxel.z));
        snapshot->cells.push_back({reference, firstVertex, 8, 8, firstTriangle, 12, false});
        previous = voxel;
        return true;
    };
    for (std::size_t index = 0; index < path.points.size(); ++index) {
        if (const auto stop = queryInterruption(options))
            return stop->status;
        const auto from = path.points[index == 0 ? 0 : index - 1].position;
        const auto to = path.points[index].position;
        const auto first = volume.worldToVoxel(from), last = volume.worldToVoxel(to);
        if (!first || !last || path.points[index].volume != volume.id())
            return PathStatus::invalidRequest;
        if (!volume.traversable(*first) || !volume.traversable(*last))
            return volume.revision() != revision ? PathStatus::staleVolume : PathStatus::noPath;
        // DDA visits at most this Manhattan bound plus tied endpoint crossings. Check before
        // allocating its traversal scratch; published cell admission remains exact below.
        const auto bound = static_cast<std::uint64_t>(std::abs(first->x - last->x))
                           + static_cast<std::uint64_t>(std::abs(first->y - last->y))
                           + static_cast<std::uint64_t>(std::abs(first->z - last->z));
        if (bound > maximumCells - snapshot->cells.size())
            return PathStatus::budgetExceeded;
        const auto trace = NavigationRaycaster::trace(volume, from, to, 0, true);
        if (trace.blocked)
            return volume.revision() != revision ? PathStatus::staleVolume : PathStatus::noPath;
        if (!append(*first))
            return PathStatus::budgetExceeded;
        for (const auto voxel : trace.traversal)
            if (!append(voxel))
                return PathStatus::budgetExceeded;
        if (!append(*last))
            return PathStatus::budgetExceeded;
    }
    if (volume.revision() != revision)
        return PathStatus::staleVolume;
    if (const auto stop = queryInterruption(options))
        return stop->status;
    if (!snapshot->valid())
        return PathStatus::invalidRequest;
    path.topology.emplace_back(0, path.points.size() - 1, std::move(snapshot));
    return PathStatus::success;
}

} // namespace beyond_the_stars::pathfinding_detail
