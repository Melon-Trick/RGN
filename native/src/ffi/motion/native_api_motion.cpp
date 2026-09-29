#include <beyond_the_stars/ffi/abi/structure_sizes.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/motion/motion_conversion.h>
#include <beyond_the_stars/ffi/motion/motion_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/queries/path_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/queries/policy_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/navigation_motion_schedule.h>
#include <beyond_the_stars/motion/following/navigation_progress_monitor.h>
#include <beyond_the_stars/motion/models/navigation_support_state.h>
#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/native_api.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>

namespace beyond_the_stars::ffi_detail {
MovementState convertMovementState(const BtsMovementState& state) noexcept {
    MovementState converted;
    converted.position = convert(state.position);
    converted.velocity = convert(state.velocity);
    converted.acceleration = convert(state.acceleration);
    converted.forward = convert(state.forward);
    converted.up = convert(state.up);
    if (hasField(&state, offsetof(BtsMovementState, support), sizeof(state.support)))
        converted.support = static_cast<NavigationSupportState>(state.support);
    return converted;
}

void copyMovementState(const MovementState& state, BtsMovementState& output) noexcept {
    output.position = convert(state.position);
    output.velocity = convert(state.velocity);
    output.acceleration = convert(state.acceleration);
    output.forward = convert(state.forward);
    output.up = convert(state.up);
    output.support = static_cast<BtsNavigationSupportState>(state.support);
}

void copyMovement(const MovementCommand& command, BtsMovementCommand& output) {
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

void writeTrajectorySample(BtsNavigationTrajectorySample& output,
                           const NavigationTrajectorySample& sample) noexcept {
    output.position = convert(sample.position);
    output.tangent = convert(sample.tangent);
    output.facing = convert(sample.facing);
    output.distance = sample.distance;
    output.normalized_distance = sample.normalizedDistance;
    output.curvature = sample.curvature;
    output.segment = static_cast<uint64_t>(sample.segment);
}
} // namespace beyond_the_stars::ffi_detail

extern "C" {

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_trajectory_create(const BtsNavigationPath* path,
                                 const BtsNavigationVolume* volume,
                                 const BtsNavigationTrajectorySettings* settings,
                                 BtsNavigationTrajectory** output_trajectory) {
    const BtsSmoothingSettings smoothing = BTS_SMOOTHING_SETTINGS_INIT;
    return bts_navigation_trajectory_create_configured(
        path, volume, settings, &smoothing, output_trajectory);
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_trajectory_create_configured(const BtsNavigationPath* path,
                                            const BtsNavigationVolume* volume,
                                            const BtsNavigationTrajectorySettings* settings,
                                            const BtsSmoothingSettings* smoothing,
                                            BtsNavigationTrajectory** output_trajectory) {
    return bts_navigation_trajectory_create_custom(
        path, volume, settings, smoothing, nullptr, output_trajectory);
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_trajectory_create_custom(const BtsNavigationPath* path,
                                        const BtsNavigationVolume* volume,
                                        const BtsNavigationTrajectorySettings* settings,
                                        const BtsSmoothingSettings* smoothing,
                                        const BtsSmoothingStrategy* strategy,
                                        BtsNavigationTrajectory** output_trajectory) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!output_trajectory)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "output trajectory is null");
    *output_trajectory = nullptr;
    const auto convertedSettings = convertTrajectorySettings(settings);
    auto preferences = convertSmoothingSettings(smoothing);
    if (preferences && strategy)
        preferences->strategy = strategy->value;
    if (!path || !volume || !volume->value || !convertedSettings || !preferences)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid trajectory request");
    return protect([&]() -> BtsNavigationStatus {
        auto built = NavigationTrajectory::build(
            path->value, *volume->value, *convertedSettings, *preferences);
        if (!built)
            return fail(BTS_NAVIGATION_BUILD_FAILED,
                        built.message.empty() ? "trajectory build failed" : built.message);
        auto trajectory = std::make_unique<BtsNavigationTrajectory>();
        trajectory->value = std::move(*built.trajectory);
        *output_trajectory = trajectory.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}

void BTS_NATIVE_CALL bts_navigation_trajectory_destroy(BtsNavigationTrajectory* trajectory) {
    delete trajectory;
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_trajectory_get_info(
    const BtsNavigationTrajectory* trajectory, BtsNavigationTrajectoryInfo* output_info) {
    using namespace beyond_the_stars::ffi_detail;
    if (!trajectory || !trajectory->value.valid()
        || !validStructure(output_info, trajectoryInfoSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid trajectory info request");
    output_info->length = trajectory->value.length();
    output_info->segment_count = static_cast<uint64_t>(trajectory->value.segmentCount());
    output_info->sample_count = static_cast<uint64_t>(trajectory->value.sampleCount());
    output_info->volume_revision = trajectory->value.volumeRevision();
    return BTS_NAVIGATION_SUCCESS;
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_trajectory_sample(const BtsNavigationTrajectory* trajectory,
                                 float distance,
                                 BtsNavigationTrajectorySample* output_sample) {
    using namespace beyond_the_stars::ffi_detail;
    if (!trajectory || !trajectory->value.valid()
        || !validStructure(output_sample, trajectorySampleSize) || !std::isfinite(distance))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid trajectory sample request");
    const auto sample = trajectory->value.sample(distance);
    if (!sample)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "trajectory distance is outside its range");
    writeTrajectorySample(*output_sample, *sample);
    return BTS_NAVIGATION_SUCCESS;
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_movement_controller_create(const BtsNavigationAgentProfile* agent,
                               const BtsMovementControllerSettings* settings,
                               BtsMovementController** output_controller) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!output_controller)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "output movement controller is null");
    *output_controller = nullptr;
    return protect([&]() -> BtsNavigationStatus {
        const auto convertedAgent = convertAgentProfile(agent);
        const auto convertedSettings = convertMovementSettings(settings);
        if (!convertedAgent || !convertedSettings)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid movement controller settings");
        auto controller = std::make_unique<BtsMovementController>();
        controller->value =
            std::make_unique<MovementController>(*convertedAgent, *convertedSettings);
        if (!controller->value->valid())
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "movement controller creation failed");
        *output_controller = controller.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}

void BTS_NATIVE_CALL bts_movement_controller_destroy(BtsMovementController* controller) {
    delete controller;
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_movement_controller_set_path(BtsMovementController* controller, const BtsNavigationPath* path) {
    using namespace beyond_the_stars::ffi_detail;
    if (!controller || !controller->value || !path)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid movement path request");
    return protect([&]() -> BtsNavigationStatus {
        return controller->value->setPath(path->value)
                   ? BTS_NAVIGATION_SUCCESS
                   : fail(BTS_NAVIGATION_INVALID_ARGUMENT, "movement path was rejected");
    });
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_movement_controller_set_trajectory(BtsMovementController* controller,
                                       const BtsNavigationPath* path,
                                       const BtsNavigationVolume* volume,
                                       const BtsNavigationTrajectorySettings* settings) {
    const BtsSmoothingSettings smoothing = BTS_SMOOTHING_SETTINGS_INIT;
    return bts_movement_controller_set_trajectory_configured(
        controller, path, volume, settings, &smoothing);
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_movement_controller_set_trajectory_configured(BtsMovementController* controller,
                                                  const BtsNavigationPath* path,
                                                  const BtsNavigationVolume* volume,
                                                  const BtsNavigationTrajectorySettings* settings,
                                                  const BtsSmoothingSettings* smoothing) {
    return bts_movement_controller_set_trajectory_custom(
        controller, path, volume, settings, smoothing, nullptr);
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_movement_controller_set_trajectory_custom(BtsMovementController* controller,
                                              const BtsNavigationPath* path,
                                              const BtsNavigationVolume* volume,
                                              const BtsNavigationTrajectorySettings* settings,
                                              const BtsSmoothingSettings* smoothing,
                                              const BtsSmoothingStrategy* strategy) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    const auto convertedSettings = convertTrajectorySettings(settings);
    auto preferences = convertSmoothingSettings(smoothing);
    if (preferences && strategy)
        preferences->strategy = strategy->value;
    if (!controller || !controller->value || !path || !volume || !volume->value
        || !convertedSettings || !preferences)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid movement trajectory request");
    return protect([&]() -> BtsNavigationStatus {
        auto built = NavigationTrajectory::build(
            path->value, *volume->value, *convertedSettings, *preferences);
        if (!built)
            return fail(BTS_NAVIGATION_BUILD_FAILED,
                        built.message.empty() ? "movement trajectory build failed" : built.message);
        return controller->value->setTrajectory(std::move(*built.trajectory))
                   ? BTS_NAVIGATION_SUCCESS
                   : fail(BTS_NAVIGATION_INVALID_ARGUMENT, "movement trajectory was rejected");
    });
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_movement_controller_update(BtsMovementController* controller,
                               const BtsMovementState* state,
                               float delta_time,
                               BtsMovementCommand* output_command) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!controller || !controller->value || !validStructure(state, movementStateSize)
        || !validStructure(output_command, movementCommandSize) || !std::isfinite(delta_time)
        || delta_time <= 0.0F)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid movement update request");
    return protect([&]() -> BtsNavigationStatus {
        const MovementState converted = convertMovementState(*state);
        const MovementCommand command = controller->value->update(converted, delta_time);
        if (!command.valid)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                        "movement state or controller path is invalid");
        copyMovement(command, *output_command);
        return BTS_NAVIGATION_SUCCESS;
    });
}

void BTS_NATIVE_CALL bts_movement_controller_clear(BtsMovementController* controller) {
    if (controller && controller->value)
        controller->value->clear();
}

BtsNavigationStatus BTS_NATIVE_CALL bts_movement_controller_get_progress(
    const BtsMovementController* controller, BtsMovementProgress* output_progress) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!controller || !controller->value || !validStructure(output_progress, movementProgressSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid movement progress request");
    const NavigationProgressSnapshot progress = controller->value->progress();
    output_progress->path_point_index = static_cast<uint64_t>(progress.pathPointIndex);
    output_progress->seconds_without_progress = progress.secondsWithoutProgress;
    output_progress->reference_remaining_distance = progress.referenceRemainingDistance;
    output_progress->status = progress.status == NavigationProgressStatus::stalled
                                  ? BTS_NAVIGATION_STALLED
                                  : BTS_NAVIGATION_PROGRESSING;
    return BTS_NAVIGATION_SUCCESS;
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_movement_controller_set_braking(BtsMovementController* controller, uint32_t braking) {
    using namespace beyond_the_stars::ffi_detail;
    if (!controller || !controller->value || braking > 1)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid controller braking request");
    controller->value->braking(braking != 0);
    return BTS_NAVIGATION_SUCCESS;
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_movement_controller_get_braking(const BtsMovementController* controller, uint32_t* braking) {
    using namespace beyond_the_stars::ffi_detail;
    if (!controller || !controller->value || !braking)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid controller braking output");
    *braking = controller->value->isBraking() ? 1U : 0U;
    return BTS_NAVIGATION_SUCCESS;
}
} // extern "C"

BtsNavigationStatus BTS_NATIVE_CALL bts_movement_controller_snapshot(
    const BtsMovementController* controller, BtsMovementController** output) {
    using namespace beyond_the_stars::ffi_detail;
    if (!controller || !controller->value || !output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid controller snapshot input");
    *output = nullptr;
    return protect([&]() -> BtsNavigationStatus {
        auto copied = beyond_the_stars::snapshotMotionController(*controller->value);
        if (!copied)
            return fail(BTS_NAVIGATION_NOT_READY, "continuous retained motion plan required");
        auto result = std::make_unique<BtsMovementController>();
        result->value = std::make_unique<beyond_the_stars::MovementController>(std::move(*copied));
        *output = result.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}

BtsNavigationStatus BTS_NATIVE_CALL bts_movement_controller_set_motion_plan(
    BtsMovementController* controller, const BtsMotionPlan* plan) {
    using namespace beyond_the_stars::ffi_detail;
    if (!controller || !controller->value || !plan)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid controller motion plan input");
    return protect([&]() -> BtsNavigationStatus {
        return controller->value->setMotionPlan(plan->value)
                   ? BTS_NAVIGATION_SUCCESS
                   : fail(BTS_NAVIGATION_INVALID_ARGUMENT, "controller motion plan rejected");
    });
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_trajectory_sample_span(const BtsNavigationTrajectory* trajectory,
                                      uint64_t span,
                                      float parameter,
                                      BtsNavigationTrajectorySample* output) {
    using namespace beyond_the_stars::ffi_detail;
    if (!trajectory || !trajectory->value.valid() || !validStructure(output, trajectorySampleSize)
        || span > std::numeric_limits<std::size_t>::max())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid trajectory span sample");
    const auto sample = trajectory->value.sampleSpan(static_cast<std::size_t>(span), parameter);
    if (!sample)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "trajectory span/parameter outside range");
    writeTrajectorySample(*output, *sample);
    return BTS_NAVIGATION_SUCCESS;
}
