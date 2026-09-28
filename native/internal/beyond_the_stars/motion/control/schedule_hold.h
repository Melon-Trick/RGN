#pragma once
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>

#include <cmath>
#include <vector>

namespace beyond_the_stars::motion_detail {
template <class Points>
inline bool appendScheduleHold(Points& points, double duration) {
    if (duration == 0)
        return true;
    const auto last = points.back();
    const double end = last.seconds + duration;
    if (!std::isfinite(end) || end <= last.seconds)
        return false;
    points.push_back({last.position, end});
    return true;
}
} // namespace beyond_the_stars::motion_detail
