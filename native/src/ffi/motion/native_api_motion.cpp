#include <rgn/ffi/abi/structure_sizes.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/motion/motion_conversion.h>
#include <rgn/ffi/motion/motion_handles.h>  // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/queries/path_handle.h>    // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/queries/policy_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/following/navigation_progress_monitor.h>
#include <rgn/motion/models/navigation_support_state.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/native_api.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>

namespace rgn::ffi_detail {
MovementState convertMovementState(const RgnMovementState& state) noexcept {
    MovementState converted;
    converted.position = convert(state.position);
    converted.velocity = convert(state.velocity);
    converted.acceleration = convert(state.acceleration);
    converted.forward = convert(state.forward);
    converted.up = convert(state.up);
    if (hasField(&state, offsetof(RgnMovementState, support), sizeof(state.support)))
        converted.support = static_cast<NavigationSupportState>(state.support);
    return converted;
}

void copyMovementState(const MovementState& state, RgnMovementState& output) noexcept {
    output.position = convert(state.position);
    output.velocity = convert(state.velocity);
    output.acceleration = convert(state.acceleration);
    output.forward = convert(state.forward);
    output.up = convert(state.up);
    output.support = static_cast<RgnNavigationSupportState>(state.support);
}

void copyMovement(const MovementCommand& command, RgnMovementCommand& output) {
    output.desired_direction = convert(command.desiredDirection);
    output.desired_velocity = convert(command.desiredVelocity);
    output.desired_acceleration = convert(command.desiredAcceleration);
    output.desired_jerk = convert(command.desiredJerk);
    output.desired_forward = convert(command.desiredForward);
    output.desired_up = convert(command.desiredUp);
    output.target = convert(command.target);
    output.desired_speed = command.desiredSpeed;
    output.remaining_distance = command.remainingDistance;
    output.path_point_index = static_cast<uint64_t>(command.pathPointIndex);
    output.reached_path_end = command.reachedPathEnd ? 1U : 0U;
    output.valid = command.valid ? 1U : 0U;
}

void writeTrajectorySample(RgnNavigationTrajectorySample& output,
                           const NavigationTrajectorySample& sample) noexcept {
    output.position = convert(sample.position);
    output.tangent = convert(sample.tangent);
    output.facing = convert(sample.facing);
    output.distance = sample.distance;
    output.normalized_distance = sample.normalizedDistance;
    output.curvature = sample.curvature;
    output.segment = static_cast<uint64_t>(sample.segment);
}
} // namespace rgn::ffi_detail

extern "C" {

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_trajectory_create(const RgnNavigationPath* path,
                                 const RgnNavigationVolume* volume,
                                 const RgnNavigationTrajectorySettings* settings,
                                 RgnNavigationTrajectory** output_trajectory) {
    const RgnSmoothingSettings smoothing = RGN_SMOOTHING_SETTINGS_INIT;
    return rgn_navigation_trajectory_create_configured(
        path, volume, settings, &smoothing, output_trajectory);
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_trajectory_create_configured(const RgnNavigationPath* path,
                                            const RgnNavigationVolume* volume,
                                            const RgnNavigationTrajectorySettings* settings,
                                            const RgnSmoothingSettings* smoothing,
                                            RgnNavigationTrajectory** output_trajectory) {
    return rgn_navigation_trajectory_create_custom(
        path, volume, settings, smoothing, nullptr, output_trajectory);
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_trajectory_create_custom(const RgnNavigationPath* path,
                                        const RgnNavigationVolume* volume,
                                        const RgnNavigationTrajectorySettings* settings,
                                        const RgnSmoothingSettings* smoothing,
                                        const RgnSmoothingStrategy* strategy,
                                        RgnNavigationTrajectory** output_trajectory) {
    using namespace rgn;
    using namespace rgn::ffi_detail;
    if (!output_trajectory)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "output trajectory is null");
    *output_trajectory = nullptr;
    const auto convertedSettings = convertTrajectorySettings(settings);
    auto preferences = convertSmoothingSettings(smoothing);
    if (preferences && strategy)
        preferences->strategy = strategy->value;
    if (!path || !volume || !volume->value || !convertedSettings || !preferences)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid trajectory request");
    return protect([&]() -> RgnNavigationStatus {
        auto built = NavigationTrajectory::build(
            path->value, *volume->value, *convertedSettings, *preferences);
        if (!built)
            return fail(RGN_NAVIGATION_BUILD_FAILED,
                        built.message.empty() ? "trajectory build failed" : built.message);
        auto trajectory = std::make_unique<RgnNavigationTrajectory>();
        trajectory->value = std::move(*built.trajectory);
        *output_trajectory = trajectory.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}

void RGN_NATIVE_CALL rgn_navigation_trajectory_destroy(RgnNavigationTrajectory* trajectory) {
    delete trajectory;
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_trajectory_get_info(
    const RgnNavigationTrajectory* trajectory, RgnNavigationTrajectoryInfo* output_info) {
    using namespace rgn::ffi_detail;
    if (!trajectory || !trajectory->value.valid()
        || !validStructure(output_info, trajectoryInfoSize))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid trajectory info request");
    output_info->length = trajectory->value.length();
    output_info->segment_count = static_cast<uint64_t>(trajectory->value.segmentCount());
    output_info->sample_count = static_cast<uint64_t>(trajectory->value.sampleCount());
    output_info->volume_revision = trajectory->value.volumeRevision();
    return RGN_NAVIGATION_SUCCESS;
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_trajectory_sample(const RgnNavigationTrajectory* trajectory,
                                 float distance,
                                 RgnNavigationTrajectorySample* output_sample) {
    using namespace rgn::ffi_detail;
    if (!trajectory || !trajectory->value.valid()
        || !validStructure(output_sample, trajectorySampleSize) || !std::isfinite(distance))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid trajectory sample request");
    const auto sample = trajectory->value.sample(distance);
    if (!sample)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "trajectory distance is outside its range");
    writeTrajectorySample(*output_sample, *sample);
    return RGN_NAVIGATION_SUCCESS;
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_movement_controller_create(const RgnNavigationAgentProfile* agent,
                               const RgnMovementControllerSettings* settings,
                               RgnMovementController** output_controller) {
    using namespace rgn;
    using namespace rgn::ffi_detail;
    if (!output_controller)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "output movement controller is null");
    *output_controller = nullptr;
    return protect([&]() -> RgnNavigationStatus {
        const auto convertedAgent = convertAgentProfile(agent);
        const auto convertedSettings = convertMovementSettings(settings);
        if (!convertedAgent || !convertedSettings)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid movement controller settings");
        auto controller = std::make_unique<RgnMovementController>();
        controller->value =
            std::make_unique<MovementController>(*convertedAgent, *convertedSettings);
        if (!controller->value->valid())
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "movement controller creation failed");
        *output_controller = controller.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}

void RGN_NATIVE_CALL rgn_movement_controller_destroy(RgnMovementController* controller) {
    delete controller;
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_movement_controller_set_path(RgnMovementController* controller, const RgnNavigationPath* path) {
    using namespace rgn::ffi_detail;
    if (!controller || !controller->value || !path)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid movement path request");
    return protect([&]() -> RgnNavigationStatus {
        return controller->value->setPath(path->value)
                   ? RGN_NAVIGATION_SUCCESS
                   : fail(RGN_NAVIGATION_INVALID_ARGUMENT, "movement path was rejected");
    });
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_movement_controller_set_trajectory(RgnMovementController* controller,
                                       const RgnNavigationPath* path,
                                       const RgnNavigationVolume* volume,
                                       const RgnNavigationTrajectorySettings* settings) {
    const RgnSmoothingSettings smoothing = RGN_SMOOTHING_SETTINGS_INIT;
    return rgn_movement_controller_set_trajectory_configured(
        controller, path, volume, settings, &smoothing);
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_movement_controller_set_trajectory_configured(RgnMovementController* controller,
                                                  const RgnNavigationPath* path,
                                                  const RgnNavigationVolume* volume,
                                                  const RgnNavigationTrajectorySettings* settings,
                                                  const RgnSmoothingSettings* smoothing) {
    return rgn_movement_controller_set_trajectory_custom(
        controller, path, volume, settings, smoothing, nullptr);
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_movement_controller_set_trajectory_custom(RgnMovementController* controller,
                                              const RgnNavigationPath* path,
                                              const RgnNavigationVolume* volume,
                                              const RgnNavigationTrajectorySettings* settings,
                                              const RgnSmoothingSettings* smoothing,
                                              const RgnSmoothingStrategy* strategy) {
    using namespace rgn;
    using namespace rgn::ffi_detail;
    const auto convertedSettings = convertTrajectorySettings(settings);
    auto preferences = convertSmoothingSettings(smoothing);
    if (preferences && strategy)
        preferences->strategy = strategy->value;
    if (!controller || !controller->value || !path || !volume || !volume->value
        || !convertedSettings || !preferences)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid movement trajectory request");
    return protect([&]() -> RgnNavigationStatus {
        auto built = NavigationTrajectory::build(
            path->value, *volume->value, *convertedSettings, *preferences);
        if (!built)
            return fail(RGN_NAVIGATION_BUILD_FAILED,
                        built.message.empty() ? "movement trajectory build failed" : built.message);
        return controller->value->setTrajectory(std::move(*built.trajectory))
                   ? RGN_NAVIGATION_SUCCESS
                   : fail(RGN_NAVIGATION_INVALID_ARGUMENT, "movement trajectory was rejected");
    });
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_movement_controller_update(RgnMovementController* controller,
                               const RgnMovementState* state,
                               float delta_time,
                               RgnMovementCommand* output_command) {
    using namespace rgn;
    using namespace rgn::ffi_detail;
    if (!controller || !controller->value || !validStructure(state, movementStateSize)
        || !validStructure(output_command, movementCommandSize) || !std::isfinite(delta_time)
        || delta_time <= 0.0F)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid movement update request");
    return protect([&]() -> RgnNavigationStatus {
        const MovementState converted = convertMovementState(*state);
        const MovementCommand command = controller->value->update(converted, delta_time);
        if (!command.valid)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT,
                        "movement state or controller path is invalid");
        copyMovement(command, *output_command);
        return RGN_NAVIGATION_SUCCESS;
    });
}

void RGN_NATIVE_CALL rgn_movement_controller_clear(RgnMovementController* controller) {
    if (controller && controller->value)
        controller->value->clear();
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_movement_controller_get_progress(
    const RgnMovementController* controller, RgnMovementProgress* output_progress) {
    using namespace rgn;
    using namespace rgn::ffi_detail;
    if (!controller || !controller->value || !validStructure(output_progress, movementProgressSize))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid movement progress request");
    const NavigationProgressSnapshot progress = controller->value->progress();
    output_progress->path_point_index = static_cast<uint64_t>(progress.pathPointIndex);
    output_progress->seconds_without_progress = progress.secondsWithoutProgress;
    output_progress->reference_remaining_distance = progress.referenceRemainingDistance;
    output_progress->status = progress.status == NavigationProgressStatus::stalled
                                  ? RGN_NAVIGATION_STALLED
                                  : RGN_NAVIGATION_PROGRESSING;
    return RGN_NAVIGATION_SUCCESS;
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_movement_controller_set_braking(RgnMovementController* controller, uint32_t braking) {
    using namespace rgn::ffi_detail;
    if (!controller || !controller->value || braking > 1)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid controller braking request");
    controller->value->braking(braking != 0);
    return RGN_NAVIGATION_SUCCESS;
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_movement_controller_get_braking(const RgnMovementController* controller, uint32_t* braking) {
    using namespace rgn::ffi_detail;
    if (!controller || !controller->value || !braking)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid controller braking output");
    *braking = controller->value->isBraking() ? 1U : 0U;
    return RGN_NAVIGATION_SUCCESS;
}
} // extern "C"

RgnNavigationStatus RGN_NATIVE_CALL rgn_movement_controller_snapshot(
    const RgnMovementController* controller, RgnMovementController** output) {
    using namespace rgn::ffi_detail;
    if (!controller || !controller->value || !output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid controller snapshot input");
    *output = nullptr;
    return protect([&]() -> RgnNavigationStatus {
        auto copied = rgn::snapshotMotionController(*controller->value);
        if (!copied)
            return fail(RGN_NAVIGATION_NOT_READY, "continuous retained motion plan required");
        auto result = std::make_unique<RgnMovementController>();
        result->value = std::make_unique<rgn::MovementController>(std::move(*copied));
        *output = result.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_movement_controller_set_motion_plan(
    RgnMovementController* controller, const RgnMotionPlan* plan) {
    using namespace rgn::ffi_detail;
    if (!controller || !controller->value || !plan)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid controller motion plan input");
    return protect([&]() -> RgnNavigationStatus {
        return controller->value->setMotionPlan(plan->value)
                   ? RGN_NAVIGATION_SUCCESS
                   : fail(RGN_NAVIGATION_INVALID_ARGUMENT, "controller motion plan rejected");
    });
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_trajectory_sample_span(const RgnNavigationTrajectory* trajectory,
                                      uint64_t span,
                                      float parameter,
                                      RgnNavigationTrajectorySample* output) {
    using namespace rgn::ffi_detail;
    if (!trajectory || !trajectory->value.valid() || !validStructure(output, trajectorySampleSize)
        || span > std::numeric_limits<std::size_t>::max())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid trajectory span sample");
    const auto sample = trajectory->value.sampleSpan(static_cast<std::size_t>(span), parameter);
    if (!sample)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "trajectory span/parameter outside range");
    writeTrajectorySample(*output, *sample);
    return RGN_NAVIGATION_SUCCESS;
}
