#include <rgn/motion/control/moving_formation_work.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <cstddef>

namespace rgn::moving_formation_detail {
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
} // namespace rgn::moving_formation_detail
