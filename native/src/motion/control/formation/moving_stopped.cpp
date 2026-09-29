#include <beyond_the_stars/motion/control/moving_formation_work.h>

#include <cstddef>
#include <span>

#include "beyond_the_stars/navigation/foundation/navigation_transform.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
namespace beyond_the_stars::moving_formation_detail {
void executeStopped(Work& work,
                    std::span<const NavigationTransform> guide,
                    std::span<const Targets> targets) {
    auto& result = work.result;
    const auto agents = work.agents;
    for (std::size_t first = 0; first < guide.size();) {
        auto origins = work.storage<Vec3>();
        for (const auto& track : result.tracks)
            origins.push_back(track.points.back().position);
        const auto reference = [&](std::size_t end) {
            std::size_t member = 0;
            for (std::size_t i = 1; i < agents.size(); ++i)
                if (distanceSquared(origins[i], targets[end][i])
                    > distanceSquared(origins[member], targets[end][member]))
                    member = i;
            return member;
        };
        const auto compatible = [&](std::size_t end) {
            const auto member = reference(end);
            const auto delta = targets[end][member] - origins[member];
            const auto squared = delta.lengthSquared();
            if (squared == 0)
                return false;
            float previous = -1;
            for (std::size_t knot = first; knot < end; ++knot) {
                const float phase = dot(targets[knot][member] - origins[member], delta) / squared;
                if (phase < 0 || phase >= 1 || phase < previous)
                    return false;
                previous = phase;
                for (std::size_t i = 0; i < agents.size(); ++i) {
                    work.check();
                    const auto expected = origins[i] + (targets[end][i] - origins[i]) * phase;
                    // Numerical collinearity only. The actual merged chord is re-certified.
                    if (distance(expected, targets[knot][i]) > 1.e-5F)
                        return false;
                }
            }
            return true;
        };
        std::size_t last = first;
        while (last + 1 < guide.size() && compatible(last + 1))
            ++last;
        result.failedFrame = last;
        const auto member = reference(last);
        const auto pointStart = result.tracks[member].points.size() - 1;
        work.leg(targets[last]);
        const auto& track = result.tracks[member].points;
        const auto delta = targets[last][member] - origins[member];
        for (std::size_t frame = first; frame <= last; ++frame) {
            auto& output = result.frames[frame];
            output.seconds = track.back().seconds;
            const float wanted = dot(targets[frame][member] - origins[member], delta);
            if (wanted == 0) {
                output.seconds = track[pointStart].seconds;
                continue;
            }
            for (std::size_t point = pointStart + 1; point < track.size(); ++point) {
                const auto from = dot(track[point - 1].position - origins[member], delta);
                const auto to = dot(track[point].position - origins[member], delta);
                if (to >= wanted && to > from) {
                    const double phase = double(wanted - from) / double(to - from);
                    output.seconds = track[point - 1].seconds
                                     + (track[point].seconds - track[point - 1].seconds) * phase;
                    break;
                }
            }
        }
        first = last + 1;
    }
}
} // namespace beyond_the_stars::moving_formation_detail
