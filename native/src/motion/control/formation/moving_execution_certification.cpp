#include <beyond_the_stars/motion/control/moving_formation_work.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <cstddef>

namespace beyond_the_stars::moving_formation_detail {
void Work::certifyAppended(std::size_t originalSize) {
    auto previous = storage<Vec3>(agents.size());
    auto next = storage<Vec3>(agents.size());
    for (std::size_t point = originalSize; point < result.tracks.front().points.size(); ++point) {
        for (std::size_t member = 0; member < agents.size(); ++member) {
            const auto& points = result.tracks[member].points;
            previous[member] = points[point - 1].position;
            next[member] = points[point].position;
            if (!permits(member, previous[member], next[member]))
                fail(PathStatus::noPath, Reason::terrain);
        }
        certifySeparation(previous, next);
    }
}
} // namespace beyond_the_stars::moving_formation_detail
