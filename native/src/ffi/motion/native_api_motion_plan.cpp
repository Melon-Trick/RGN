#include <rgn/engine/navigation_engine.h>
#include <rgn/ffi/abi/structure_sizes.h>
#include <rgn/ffi/engine/engine_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/engine/native_api_engine_shared.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/motion/actions/native_api_action_shared.h>
#include <rgn/ffi/motion/motion_conversion.h>
#include <rgn/ffi/motion/motion_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/queries/path_handle.h>   // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/native_api.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>

namespace {

uint32_t fittingStatus(const rgn::MotionPlan& plan) noexcept {
    using rgn::NavigationTrajectoryBuildStatus;
    const auto status = plan.fittingStatus();
    if (!status)
        return RGN_TRAJECTORY_FITTING_NOT_ATTEMPTED;
    switch (*status) {
        case NavigationTrajectoryBuildStatus::success:
            return RGN_TRAJECTORY_FITTING_SUCCESS;
        case NavigationTrajectoryBuildStatus::invalidSettings:
            return RGN_TRAJECTORY_FITTING_INVALID_SETTINGS;
        case NavigationTrajectoryBuildStatus::invalidPath:
            return RGN_TRAJECTORY_FITTING_INVALID_PATH;
        case NavigationTrajectoryBuildStatus::noCollisionFreeCurve:
            return RGN_TRAJECTORY_FITTING_NO_COLLISION_FREE_CURVE;
        case NavigationTrajectoryBuildStatus::customSmoothingFailed:
            return RGN_TRAJECTORY_FITTING_CUSTOM_SMOOTHING_FAILED;
        case NavigationTrajectoryBuildStatus::sampleBudgetExceeded:
            return RGN_TRAJECTORY_FITTING_SAMPLE_BUDGET_EXCEEDED;
    }
    return RGN_TRAJECTORY_FITTING_INVALID_PATH;
}

} // namespace

extern "C" {

RgnNavigationStatus RGN_NATIVE_CALL
rgn_motion_plan_get_diagnostics(const RgnMotionPlan* plan, RgnMotionPlanDiagnostics* output) {
    using namespace rgn::ffi_detail;
    if (!plan || !validStructure(output, sizeof(RgnMotionPlanDiagnostics)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid motion plan diagnostics request");
    const auto stamp = plan->value.constraintStamp();
    output->fitting_status = fittingStatus(plan->value);
    output->has_constraint_stamp = stamp.has_value() ? 1U : 0U;
    output->constraint_domain = stamp ? stamp->domain.value() : 0;
    output->constraint_source = stamp ? stamp->source : 0;
    output->constraint_revision = stamp ? stamp->revision : 0;
    return RGN_NAVIGATION_SUCCESS;
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_get_motion_plan(const RgnNavigationEngine* engine,
                                      const RgnNavigationEngineHandle* agent,
                                      RgnMotionPlan** output) {
    using namespace rgn::ffi_detail;
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "output motion plan is null");
    *output = nullptr;
    if (!engine || !engine->value || !agent || !agentHandle(*agent).valid())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid motion plan request");
    return protect([&]() -> RgnNavigationStatus {
        auto plan = engine->value->motionPlan(agentHandle(*agent));
        if (!plan)
            return fail(RGN_NAVIGATION_NOT_READY, "no prepared motion plan");
        auto result = std::make_unique<RgnMotionPlan>();
        result->value = std::move(*plan);
        *output = result.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}

void RGN_NATIVE_CALL rgn_motion_plan_destroy(RgnMotionPlan* plan) {
    delete plan;
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_motion_plan_get_info(const RgnMotionPlan* plan,
                                                             uint32_t* outputStatus,
                                                             RgnNavigationTrajectoryInfo* output) {
    using namespace rgn::ffi_detail;
    if (!plan || !outputStatus || !validStructure(output, trajectoryInfoSize))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid motion plan info request");
    *outputStatus = static_cast<uint32_t>(plan->value.status());
    const auto* curve = plan->value.trajectory();
    output->length = curve ? curve->length() : 0.0F;
    output->segment_count = curve ? static_cast<uint64_t>(curve->segmentCount()) : 0;
    output->sample_count = curve ? static_cast<uint64_t>(curve->sampleCount()) : 0;
    output->volume_revision = curve ? curve->volumeRevision() : 0;
    return RGN_NAVIGATION_SUCCESS;
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_motion_plan_sample(const RgnMotionPlan* plan,
                                                           float distance,
                                                           RgnNavigationTrajectorySample* output) {
    using namespace rgn::ffi_detail;
    if (!plan || !validStructure(output, trajectorySampleSize) || !std::isfinite(distance)
        || distance < 0.0F)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid motion plan sample request");
    const auto* curve = plan->value.trajectory();
    if (!curve)
        return fail(RGN_NAVIGATION_NOT_READY, "discrete fallback has no certified curve");
    const auto sample = curve->sample(distance);
    if (!sample)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "motion sample is unavailable");
    writeTrajectorySample(*output, *sample);
    return RGN_NAVIGATION_SUCCESS;
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_motion_plan_get_path(const RgnMotionPlan* plan,
                                                             RgnNavigationPath** output) {
    using namespace rgn::ffi_detail;
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "output motion path is null");
    *output = nullptr;
    if (!plan)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "motion plan is null");
    return protect([&]() -> RgnNavigationStatus {
        auto path = std::make_unique<RgnNavigationPath>();
        path->value = plan->value.path();
        *output = path.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_motion_plan_get_segment_count(const RgnMotionPlan* plan,
                                                                      uint64_t* output) {
    using namespace rgn::ffi_detail;
    if (!plan || !output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid motion segment count request");
    *output = static_cast<uint64_t>(plan->value.segmentCount());
    return RGN_NAVIGATION_SUCCESS;
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_motion_plan_get_segment(const RgnMotionPlan* plan,
                                                                uint64_t index,
                                                                RgnMotionPlanSegmentInfo* info,
                                                                RgnMotionPlan** output) {
    using namespace rgn::ffi_detail;
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "output motion segment is null");
    *output = nullptr;
    if (!plan || index >= plan->value.segmentCount() || !validStructure(info, sizeof(*info)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid motion segment request");
    return protect([&]() -> RgnNavigationStatus {
        const auto selected = static_cast<std::size_t>(index);
        const auto range = plan->value.segmentRange(selected);
        auto leaf = plan->value.segment(selected);
        auto captured = std::make_unique<RgnMotionPlan>();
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
        return RGN_NAVIGATION_SUCCESS;
    });
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_motion_plan_get_departure(const RgnMotionPlan* plan,
                                                                  uint64_t index,
                                                                  RgnMotionPlanActionInfo* output) {
    using namespace rgn::ffi_detail;
    if (!plan || index >= plan->value.segmentCount()
        || !validStructure(output, offsetof(RgnMotionPlanActionInfo, provider_domain)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid motion departure request");
    const auto selected = static_cast<std::size_t>(index);
    const auto* departure = plan->value.departure(selected);
    if (!departure)
        return fail(RGN_NAVIGATION_NOT_READY, "motion segment has no departure");
    const auto range = plan->value.segmentRange(selected);
    const auto next = plan->value.segmentRange(selected + 1);
    writeActionInfo(*output,
                    *departure,
                    plan->value.path().points[range->lastPathPoint].position,
                    plan->value.path().points[next->firstPathPoint].position);
    return RGN_NAVIGATION_SUCCESS;
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_motion_plan_get_departure_guide_point(
    const RgnMotionPlan* plan, uint64_t segmentIndex, uint64_t pointIndex, RgnVec3* output) {
    using namespace rgn::ffi_detail;
    if (!plan || !output || segmentIndex >= plan->value.segmentCount())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid departure guide request");
    const auto* action = plan->value.departure(static_cast<std::size_t>(segmentIndex));
    if (!action || pointIndex >= action->constraint.guidePoints.size())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "departure guide index is out of range");
    *output = convert(action->constraint.guidePoints[static_cast<std::size_t>(pointIndex)]);
    return RGN_NAVIGATION_SUCCESS;
}

} // extern "C"
