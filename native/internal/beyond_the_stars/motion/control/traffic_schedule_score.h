#pragma once

#include <beyond_the_stars/motion/control/navigation_traffic_arbitration.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <span>

namespace beyond_the_stars::motion_detail {
struct TrafficScheduleView {
    std::span<const NavigationTimedPoint> points;
    TrajectoryConstraintStamp stamp;
    float maximumSpeed{};
    Vec3 centerOffset{};
    /// Optional provenance per original edge, including the terminal hold. The scheduler may
    /// prepend exactly one stationary departure edge; that edge inherits the first stamp.
    std::span<const TrajectoryConstraintStamp> stamps;
};
/// The final knot holds the arrived body; its penultimate knot is physical arrival.
/// Departure waits count toward duration, while the terminal occupancy hold does not.
[[nodiscard]] PathStatus scoreTrafficSchedule(const TrafficScheduleView& schedule,
                                              const NavigationQueryPolicy& traffic,
                                              const QueryControl& control,
                                              double& seconds);
void decideTrafficGain(NavigationTrafficResult& result, const NavigationTrafficSettings& settings);
} // namespace beyond_the_stars::motion_detail
