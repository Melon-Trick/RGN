#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/world/volume_registry.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/motion/motion_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/motion/trajectory/navigation_trajectory_tracker.h>
#include <rgn/native_api.h>
#include <rgn/planning/core/navigation_planner.h>
#include <rgn/world/volume/volume.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <string_view>

using namespace rgn;
using namespace rgn::ffi_detail;
struct RgnTrajectoryTracker {
    std::shared_ptr<const Volume> source;
    NavigationTrajectoryTracker value;
    NavigationTrajectoryTrackingStatus status{NavigationTrajectoryTrackingStatus::invalid};
};
extern "C" {
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_tracker_create(const RgnSpatialQueries* source,
                              const RgnTrajectoryTrackingSettings* settings,
                              RgnTrajectoryTracker** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null tracker output");
    *output = nullptr;
    if (!source || !source->value || !validStructure(settings, sizeof(*settings))
        || settings->reserved
        || settings->maximum_projection_samples > std::numeric_limits<std::size_t>::max())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid tracker configuration");
    const NavigationTrajectoryTrackingSettings config{
        settings->maximum_deviation,
        settings->target_movement_threshold,
        settings->projection_spacing,
        static_cast<std::size_t>(settings->maximum_projection_samples)};
    if (!config.valid())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid tracking limits");
    return protect([&] {
        *output = new RgnTrajectoryTracker{source->value, NavigationTrajectoryTracker(config)};
        return RGN_NAVIGATION_SUCCESS;
    });
}
void RGN_NATIVE_CALL rgn_navigation_tracker_destroy(RgnTrajectoryTracker* tracker) {
    delete tracker;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_tracker_info(const RgnTrajectoryTracker* tracker,
                                                                RgnTrajectoryTrackingInfo* output) {
    if (!tracker || !validStructure(output, sizeof(*output)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid tracker info");
    output->status = static_cast<uint32_t>(tracker->status);
    output->projected_distance = tracker->value.projectedDistance();
    output->deviation = tracker->value.deviation();
    output->reserved = 0;
    return RGN_NAVIGATION_SUCCESS;
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_tracker_update(RgnTrajectoryTracker* tracker,
                              RgnNavigationTrajectory* trajectory,
                              const RgnVec3* agent,
                              const RgnVec3* target,
                              RgnTrajectoryTrackingInfo* output) {
    if (!tracker || !trajectory || !agent || !target || !validStructure(output, sizeof(*output)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid tracker update");
    return protect([&] {
        tracker->status = tracker->value.update(
            trajectory->value, *tracker->source, convert(*agent), convert(*target));
        return rgn_navigation_tracker_info(tracker, output);
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_tracker_reset(RgnTrajectoryTracker* tracker) {
    if (!tracker)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null tracker");
    tracker->value.reset();
    tracker->status = NavigationTrajectoryTrackingStatus::invalid;
    return RGN_NAVIGATION_SUCCESS;
}
}
