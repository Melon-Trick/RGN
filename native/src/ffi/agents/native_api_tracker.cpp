#include <beyond_the_stars/ffi/abi/native_api_internal.h>
#include <beyond_the_stars/motion/trajectory/navigation_trajectory_tracker.h>

using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;
struct BtsTrajectoryTracker {
    std::shared_ptr<const Volume> source;
    NavigationTrajectoryTracker value;
    NavigationTrajectoryTrackingStatus status{NavigationTrajectoryTrackingStatus::invalid};
};
extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_tracker_create(const BtsSpatialQueries* source,
                              const BtsTrajectoryTrackingSettings* settings,
                              BtsTrajectoryTracker** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null tracker output");
    *output = nullptr;
    if (!source || !source->value || !validStructure(settings, sizeof(*settings))
        || settings->reserved
        || settings->maximum_projection_samples > std::numeric_limits<std::size_t>::max())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid tracker configuration");
    const NavigationTrajectoryTrackingSettings config{
        settings->maximum_deviation,
        settings->target_movement_threshold,
        settings->projection_spacing,
        static_cast<std::size_t>(settings->maximum_projection_samples)};
    if (!config.valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid tracking limits");
    return protect([&] {
        *output = new BtsTrajectoryTracker{source->value, NavigationTrajectoryTracker(config)};
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_navigation_tracker_destroy(BtsTrajectoryTracker* tracker) {
    delete tracker;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_tracker_info(const BtsTrajectoryTracker* tracker,
                                                                BtsTrajectoryTrackingInfo* output) {
    if (!tracker || !validStructure(output, sizeof(*output)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid tracker info");
    output->status = static_cast<uint32_t>(tracker->status);
    output->projected_distance = tracker->value.projectedDistance();
    output->deviation = tracker->value.deviation();
    output->reserved = 0;
    return BTS_NAVIGATION_SUCCESS;
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_tracker_update(BtsTrajectoryTracker* tracker,
                              BtsNavigationTrajectory* trajectory,
                              const BtsVec3* agent,
                              const BtsVec3* target,
                              BtsTrajectoryTrackingInfo* output) {
    if (!tracker || !trajectory || !agent || !target || !validStructure(output, sizeof(*output)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid tracker update");
    return protect([&] {
        tracker->status = tracker->value.update(
            trajectory->value, *tracker->source, convert(*agent), convert(*target));
        return bts_navigation_tracker_info(tracker, output);
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_tracker_reset(BtsTrajectoryTracker* tracker) {
    if (!tracker)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null tracker");
    tracker->value.reset();
    tracker->status = NavigationTrajectoryTrackingStatus::invalid;
    return BTS_NAVIGATION_SUCCESS;
}
}
