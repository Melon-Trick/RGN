#include <beyond_the_stars/pathfinding.hpp>

#include <algorithm>

namespace beyond_the_stars {
namespace {

Vec3 catmullRom(Vec3 p0, Vec3 p1, Vec3 p2, Vec3 p3, float t) {
    const float t2 = t * t;
    const float t3 = t2 * t;
    return (p1 * 2.0F + (p2 - p0) * t +
            (p0 * 2.0F - p1 * 5.0F + p2 * 4.0F - p3) * t2 +
            (-p0 + p1 * 3.0F - p2 * 3.0F + p3) * t3) * 0.5F;
}

} // namespace

float pathLength(const Path& path) noexcept {
    float total{};
    for (std::size_t index = 1; index < path.points.size(); ++index)
        total += distance(path.points[index - 1].position, path.points[index].position);
    return total;
}

void shortcut(Path& path, const Volume& volume, float agentRadius) {
    if (path.points.size() < 3) return;
    std::vector<PathPoint> reduced;
    reduced.push_back(path.points.front());
    std::size_t anchor{};
    while (anchor + 1 < path.points.size()) {
        std::size_t next = path.points.size() - 1;
        while (next > anchor + 1 &&
               !Raycaster::lineOfSight(volume, path.points[anchor].position,
                                       path.points[next].position, agentRadius)) --next;
        reduced.push_back(path.points[next]);
        anchor = next;
    }
    path.points = std::move(reduced);
    path.cost = pathLength(path);
}

void smooth(Path& path, const Volume& volume, std::uint32_t subdivisions, float agentRadius) {
    if (path.points.size() < 3 || subdivisions == 0) return;
    subdivisions = std::min<std::uint32_t>(subdivisions, 64);
    std::vector<PathPoint> candidate;
    candidate.push_back(path.points.front());
    for (std::size_t index = 0; index + 1 < path.points.size(); ++index) {
        const Vec3 p0 = index == 0 ? path.points[index].position
                                   : path.points[index - 1].position;
        const Vec3 p1 = path.points[index].position;
        const Vec3 p2 = path.points[index + 1].position;
        const Vec3 p3 = index + 2 < path.points.size() ? path.points[index + 2].position : p2;
        Vec3 previous = candidate.back().position;
        for (std::uint32_t step = 1; step <= subdivisions; ++step) {
            const float t = static_cast<float>(step) / static_cast<float>(subdivisions);
            const Vec3 point = catmullRom(p0, p1, p2, p3, t);
            const auto voxel = volume.worldToVoxel(point);
            if (!voxel || !volume.traversable(*voxel, agentRadius) ||
                !Raycaster::lineOfSight(volume, previous, point, agentRadius)) {
                candidate.push_back(path.points[index + 1]);
                previous = path.points[index + 1].position;
                break;
            }
            candidate.push_back({point, path.points[index + 1].volume, *voxel});
            previous = point;
        }
    }
    path.points = std::move(candidate);
    path.cost = pathLength(path);
}

} // namespace beyond_the_stars
