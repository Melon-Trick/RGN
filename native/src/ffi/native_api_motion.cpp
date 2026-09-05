#include <beyond_the_stars/ffi/native_api_internal.h>
#include <beyond_the_stars/navigation/pathfinding/following/navigation_progress_monitor.h>

namespace beyond_the_stars::ffi_detail {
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
                                 BtsNavigationTrajectory** outputTrajectory) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!outputTrajectory)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "output trajectory is null");
    *outputTrajectory = nullptr;
    const auto convertedSettings = convertTrajectorySettings(settings);
    if (!path || !volume || !volume->value || !convertedSettings)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid trajectory request");
    return protect([&]() -> BtsNavigationStatus {
        auto built = NavigationTrajectory::build(path->value, *volume->value, *convertedSettings);
        if (!built)
            return fail(BTS_NAVIGATION_BUILD_FAILED,
                        built.message.empty() ? "trajectory build failed" : built.message);
        auto trajectory = std::make_unique<BtsNavigationTrajectory>();
        trajectory->value = std::move(*built.trajectory);
        *outputTrajectory = trajectory.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}

void BTS_NATIVE_CALL bts_navigation_trajectory_destroy(BtsNavigationTrajectory* trajectory) {
    delete trajectory;
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_trajectory_get_info(
    const BtsNavigationTrajectory* trajectory, BtsNavigationTrajectoryInfo* outputInfo) {
    using namespace beyond_the_stars::ffi_detail;
    if (!trajectory || !trajectory->value.valid()
        || !validStructure(outputInfo, trajectoryInfoSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid trajectory info request");
    outputInfo->length = trajectory->value.length();
    outputInfo->segment_count = static_cast<uint64_t>(trajectory->value.segmentCount());
    outputInfo->sample_count = static_cast<uint64_t>(trajectory->value.sampleCount());
    outputInfo->volume_revision = trajectory->value.volumeRevision();
    return BTS_NAVIGATION_SUCCESS;
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_trajectory_sample(const BtsNavigationTrajectory* trajectory,
                                 float distance,
                                 BtsNavigationTrajectorySample* outputSample) {
    using namespace beyond_the_stars::ffi_detail;
    if (!trajectory || !trajectory->value.valid()
        || !validStructure(outputSample, trajectorySampleSize) || !std::isfinite(distance))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid trajectory sample request");
    const auto sample = trajectory->value.sample(distance);
    if (!sample)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "trajectory distance is outside its range");
    writeTrajectorySample(*outputSample, *sample);
    return BTS_NAVIGATION_SUCCESS;
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_movement_controller_create(const BtsNavigationAgentProfile* agent,
                               const BtsMovementControllerSettings* settings,
                               BtsMovementController** outputController) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!outputController)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "output movement controller is null");
    *outputController = nullptr;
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
        *outputController = controller.release();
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
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    const auto convertedSettings = convertTrajectorySettings(settings);
    if (!controller || !controller->value || !path || !volume || !volume->value
        || !convertedSettings)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid movement trajectory request");
    return protect([&]() -> BtsNavigationStatus {
        auto built = NavigationTrajectory::build(path->value, *volume->value, *convertedSettings);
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
                               float deltaTime,
                               BtsMovementCommand* outputCommand) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!controller || !controller->value || !validStructure(state, movementStateSize)
        || !validStructure(outputCommand, movementCommandSize) || !std::isfinite(deltaTime)
        || deltaTime <= 0.0F)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid movement update request");
    return protect([&]() -> BtsNavigationStatus {
        MovementState converted;
        converted.position = convert(state->position);
        converted.velocity = convert(state->velocity);
        converted.acceleration = convert(state->acceleration);
        converted.forward = convert(state->forward);
        converted.up = convert(state->up);
        const MovementCommand command = controller->value->update(converted, deltaTime);
        if (!command.valid)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                        "movement state or controller path is invalid");
        outputCommand->desired_direction = convert(command.desiredDirection);
        outputCommand->desired_velocity = convert(command.desiredVelocity);
        outputCommand->desired_acceleration = convert(command.desiredAcceleration);
        outputCommand->desired_jerk = convert(command.desiredJerk);
        outputCommand->desired_forward = convert(command.desiredForward);
        outputCommand->desired_up = convert(command.desiredUp);
        outputCommand->target = convert(command.target);
        outputCommand->desired_speed = command.desiredSpeed;
        outputCommand->remaining_distance = command.remainingDistance;
        outputCommand->path_point_index = static_cast<uint64_t>(command.pathPointIndex);
        outputCommand->reached_path_end = command.reachedPathEnd ? 1U : 0U;
        outputCommand->valid = 1U;
        return BTS_NAVIGATION_SUCCESS;
    });
}

void BTS_NATIVE_CALL bts_movement_controller_clear(BtsMovementController* controller) {
    if (controller && controller->value)
        controller->value->clear();
}

BtsNavigationStatus BTS_NATIVE_CALL bts_movement_controller_get_progress(
    const BtsMovementController* controller, BtsMovementProgress* outputProgress) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!controller || !controller->value || !validStructure(outputProgress, movementProgressSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid movement progress request");
    const NavigationProgressSnapshot progress = controller->value->progress();
    outputProgress->path_point_index = static_cast<uint64_t>(progress.pathPointIndex);
    outputProgress->seconds_without_progress = progress.secondsWithoutProgress;
    outputProgress->reference_remaining_distance = progress.referenceRemainingDistance;
    outputProgress->status = progress.status == NavigationProgressStatus::stalled
                                 ? BTS_NAVIGATION_STALLED
                                 : BTS_NAVIGATION_PROGRESSING;
    return BTS_NAVIGATION_SUCCESS;
}

} // extern "C"
