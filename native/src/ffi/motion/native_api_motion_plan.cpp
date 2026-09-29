#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/ffi/abi/structure_sizes.h>
#include <beyond_the_stars/ffi/engine/engine_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/engine/native_api_engine_shared.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/motion/actions/native_api_action_shared.h>
#include <beyond_the_stars/ffi/motion/motion_conversion.h>
#include <beyond_the_stars/ffi/motion/motion_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/queries/path_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/native_api.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>

namespace {

uint32_t fittingStatus(const beyond_the_stars::MotionPlan& plan) noexcept {
    using beyond_the_stars::NavigationTrajectoryBuildStatus;
    const auto status = plan.fittingStatus();
    if (!status)
        return BTS_TRAJECTORY_FITTING_NOT_ATTEMPTED;
    switch (*status) {
        case NavigationTrajectoryBuildStatus::success:
            return BTS_TRAJECTORY_FITTING_SUCCESS;
        case NavigationTrajectoryBuildStatus::invalidSettings:
            return BTS_TRAJECTORY_FITTING_INVALID_SETTINGS;
        case NavigationTrajectoryBuildStatus::invalidPath:
            return BTS_TRAJECTORY_FITTING_INVALID_PATH;
        case NavigationTrajectoryBuildStatus::noCollisionFreeCurve:
            return BTS_TRAJECTORY_FITTING_NO_COLLISION_FREE_CURVE;
        case NavigationTrajectoryBuildStatus::customSmoothingFailed:
            return BTS_TRAJECTORY_FITTING_CUSTOM_SMOOTHING_FAILED;
        case NavigationTrajectoryBuildStatus::sampleBudgetExceeded:
            return BTS_TRAJECTORY_FITTING_SAMPLE_BUDGET_EXCEEDED;
    }
    return BTS_TRAJECTORY_FITTING_INVALID_PATH;
}

} // namespace

extern "C" {

BtsNavigationStatus BTS_NATIVE_CALL
bts_motion_plan_get_diagnostics(const BtsMotionPlan* plan, BtsMotionPlanDiagnostics* output) {
    using namespace beyond_the_stars::ffi_detail;
    if (!plan || !validStructure(output, sizeof(BtsMotionPlanDiagnostics)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid motion plan diagnostics request");
    const auto stamp = plan->value.constraintStamp();
    output->fitting_status = fittingStatus(plan->value);
    output->has_constraint_stamp = stamp.has_value() ? 1U : 0U;
    output->constraint_domain = stamp ? stamp->domain.value() : 0;
    output->constraint_source = stamp ? stamp->source : 0;
    output->constraint_revision = stamp ? stamp->revision : 0;
    return BTS_NAVIGATION_SUCCESS;
}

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
            return fail(BTS_NAVIGATION_NOT_READY, "no prepared motion plan");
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

BtsNavigationStatus BTS_NATIVE_CALL bts_motion_plan_get_segment_count(const BtsMotionPlan* plan,
                                                                      uint64_t* output) {
    using namespace beyond_the_stars::ffi_detail;
    if (!plan || !output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid motion segment count request");
    *output = static_cast<uint64_t>(plan->value.segmentCount());
    return BTS_NAVIGATION_SUCCESS;
}

BtsNavigationStatus BTS_NATIVE_CALL bts_motion_plan_get_segment(const BtsMotionPlan* plan,
                                                                uint64_t index,
                                                                BtsMotionPlanSegmentInfo* info,
                                                                BtsMotionPlan** output) {
    using namespace beyond_the_stars::ffi_detail;
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "output motion segment is null");
    *output = nullptr;
    if (!plan || index >= plan->value.segmentCount() || !validStructure(info, sizeof(*info)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid motion segment request");
    return protect([&]() -> BtsNavigationStatus {
        const auto selected = static_cast<std::size_t>(index);
        const auto range = plan->value.segmentRange(selected);
        auto leaf = plan->value.segment(selected);
        auto captured = std::make_unique<BtsMotionPlan>();
        captured->value = std::move(*leaf);
        info->provider = range ? range->provider : 0;
        info->domain = range ? range->domain.value() : 0;
        info->first_path_point = range ? static_cast<uint64_t>(range->firstPathPoint) : 0;
        info->last_path_point =
            range ? static_cast<uint64_t>(range->lastPathPoint)
                  : static_cast<uint64_t>(captured->value.path().points.size() - 1);
        info->has_departure = plan->value.departure(selected) ? 1U : 0U;
        info->reserved = 0;
        *output = captured.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}

BtsNavigationStatus BTS_NATIVE_CALL bts_motion_plan_get_departure(const BtsMotionPlan* plan,
                                                                  uint64_t index,
                                                                  BtsMotionPlanActionInfo* output) {
    using namespace beyond_the_stars::ffi_detail;
    if (!plan || index >= plan->value.segmentCount()
        || !validStructure(output, offsetof(BtsMotionPlanActionInfo, provider_domain)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid motion departure request");
    const auto selected = static_cast<std::size_t>(index);
    const auto* departure = plan->value.departure(selected);
    if (!departure)
        return fail(BTS_NAVIGATION_NOT_READY, "motion segment has no departure");
    const auto range = plan->value.segmentRange(selected);
    const auto next = plan->value.segmentRange(selected + 1);
    writeActionInfo(*output,
                    *departure,
                    plan->value.path().points[range->lastPathPoint].position,
                    plan->value.path().points[next->firstPathPoint].position);
    return BTS_NAVIGATION_SUCCESS;
}

BtsNavigationStatus BTS_NATIVE_CALL bts_motion_plan_get_departure_guide_point(
    const BtsMotionPlan* plan, uint64_t segmentIndex, uint64_t pointIndex, BtsVec3* output) {
    using namespace beyond_the_stars::ffi_detail;
    if (!plan || !output || segmentIndex >= plan->value.segmentCount())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid departure guide request");
    const auto* action = plan->value.departure(static_cast<std::size_t>(segmentIndex));
    if (!action || pointIndex >= action->constraint.guidePoints.size())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "departure guide index is out of range");
    *output = convert(action->constraint.guidePoints[static_cast<std::size_t>(pointIndex)]);
    return BTS_NAVIGATION_SUCCESS;
}

} // extern "C"
