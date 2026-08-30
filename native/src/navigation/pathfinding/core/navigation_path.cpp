#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_path.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>

#include <cstddef>

namespace beyond_the_stars {

float pathLength(const Path& path) noexcept {
    float total{};
    for (std::size_t index = 1; index < path.points.size(); ++index)
        total += distance(path.points[index - 1].position, path.points[index].position);
    return total;
}

} // namespace beyond_the_stars
