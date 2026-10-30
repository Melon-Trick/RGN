#pragma once

#include <rgn/world/geometry/trajectory_segment_query.h>

#include <cstddef>

namespace rgn {
class Volume;
namespace world_detail {
/// Existing Volume advancement kernel, shared by boolean and classified queries.
/// maximumChecks counts advancement iterations, not clearance/broad-phase work.
/// Zero performs no iteration; exhaustion is distinct from geometric rejection.
/// No retained state or budget reset; all geometry/rounding and callback costs
/// remain those of the original oracle. Exceptions propagate unchanged.
[[nodiscard]] TrajectorySegmentStatus
classifyVolumeSegment(const Volume*, Vec3 start, Vec3 end, float radius, std::size_t maximumChecks);
} // namespace world_detail
} // namespace rgn
