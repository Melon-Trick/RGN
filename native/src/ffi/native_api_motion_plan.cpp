#include <beyond_the_stars/ffi/native_api_engine_shared.h>
#include <beyond_the_stars/ffi/native_api_internal.h>

extern "C" {

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_get_motion_plan(const BtsNavigationEngine* engine,
                                      const BtsNavigationEngineHandle* agent,
                                      BtsMotionPlan** output) {
    using namespace beyond_the_stars::ffi_detail;
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "output motion plan is null");
    *output = nullptr;
    if (!engine || !engine->value || !agent || !agentHandle(*agent).valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid motion plan request");
    return protect([&]() -> BtsNavigationStatus {
        auto plan = engine->value->motionPlan(agentHandle(*agent));
        if (!plan)
            return fail(BTS_NAVIGATION_NOT_READY, "no active provider-segment motion plan");
        auto result = std::make_unique<BtsMotionPlan>();
        result->value = std::move(*plan);
        *output = result.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}

void BTS_NATIVE_CALL bts_motion_plan_destroy(BtsMotionPlan* plan) {
    delete plan;
}

BtsNavigationStatus BTS_NATIVE_CALL bts_motion_plan_get_info(const BtsMotionPlan* plan,
                                                             uint32_t* outputStatus,
                                                             BtsNavigationTrajectoryInfo* output) {
    using namespace beyond_the_stars::ffi_detail;
    if (!plan || !outputStatus || !validStructure(output, trajectoryInfoSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid motion plan info request");
    *outputStatus = static_cast<uint32_t>(plan->value.status());
    const auto* curve = plan->value.trajectory();
    output->length = curve ? curve->length() : 0.0F;
    output->segment_count = curve ? static_cast<uint64_t>(curve->segmentCount()) : 0;
    output->sample_count = curve ? static_cast<uint64_t>(curve->sampleCount()) : 0;
    output->volume_revision = curve ? curve->volumeRevision() : 0;
    return BTS_NAVIGATION_SUCCESS;
}

BtsNavigationStatus BTS_NATIVE_CALL bts_motion_plan_sample(const BtsMotionPlan* plan,
                                                           float distance,
                                                           BtsNavigationTrajectorySample* output) {
    using namespace beyond_the_stars::ffi_detail;
    if (!plan || !validStructure(output, trajectorySampleSize) || !std::isfinite(distance)
        || distance < 0.0F)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid motion plan sample request");
    const auto* curve = plan->value.trajectory();
    if (!curve)
        return fail(BTS_NAVIGATION_NOT_READY, "discrete fallback has no certified curve");
    const auto sample = curve->sample(distance);
    if (!sample)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "motion sample is unavailable");
    writeTrajectorySample(*output, *sample);
    return BTS_NAVIGATION_SUCCESS;
}

BtsNavigationStatus BTS_NATIVE_CALL bts_motion_plan_get_path(const BtsMotionPlan* plan,
                                                             BtsNavigationPath** output) {
    using namespace beyond_the_stars::ffi_detail;
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "output motion path is null");
    *output = nullptr;
    if (!plan)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "motion plan is null");
    return protect([&]() -> BtsNavigationStatus {
        auto path = std::make_unique<BtsNavigationPath>();
        path->value = plan->value.path();
        *output = path.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}

} // extern "C"
