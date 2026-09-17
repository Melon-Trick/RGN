#pragma once

#include <beyond_the_stars/engine/navigation_engine_settings.h>
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/ffi/native_api_internal.h>
#include <beyond_the_stars/motion/agent/agent_profile.h>
#include <beyond_the_stars/motion/following/navigation_progress_monitor.h>

namespace beyond_the_stars::ffi_detail {

inline NavigationEngineAgentHandle agentHandle(BtsNavigationEngineHandle handle) noexcept {
    return {handle.index, handle.generation};
}

inline NavigationRegionHandle regionHandle(BtsNavigationEngineHandle handle) noexcept {
    return {handle.index, handle.generation};
}

template <typename Handle>
BtsNavigationEngineHandle convertHandle(Handle handle) noexcept {
    return {handle.index(), handle.generation()};
}

inline BtsNavigationStatus convertEngineStatus(NavigationEngineStatus status) noexcept {
    switch (status) {
        case NavigationEngineStatus::success:
            return BTS_NAVIGATION_SUCCESS;
        case NavigationEngineStatus::invalidInput:
        case NavigationEngineStatus::notFound:
            return BTS_NAVIGATION_INVALID_ARGUMENT;
        case NavigationEngineStatus::buildFailed:
            return BTS_NAVIGATION_BUILD_FAILED;
        case NavigationEngineStatus::registrationFailed:
            return BTS_NAVIGATION_INTERNAL_ERROR;
        case NavigationEngineStatus::noRoute:
            return BTS_NAVIGATION_NO_PATH;
        case NavigationEngineStatus::cancelled:
            return BTS_NAVIGATION_CANCELLED;
        case NavigationEngineStatus::budgetExceeded:
            return BTS_NAVIGATION_BUDGET_EXCEEDED;
    }
    return BTS_NAVIGATION_INTERNAL_ERROR;
}

inline BtsNavigationStatus convertPathStatus(PathStatus status) noexcept {
    switch (status) {
        case PathStatus::success:
        case PathStatus::partial:
            return BTS_NAVIGATION_SUCCESS;
        case PathStatus::noPath:
        case PathStatus::staleVolume:
            return BTS_NAVIGATION_NO_PATH;
        case PathStatus::invalidRequest:
            return BTS_NAVIGATION_INVALID_ARGUMENT;
        case PathStatus::budgetExceeded:
            return BTS_NAVIGATION_BUDGET_EXCEEDED;
        case PathStatus::cancelled:
            return BTS_NAVIGATION_CANCELLED;
        case PathStatus::timedOut:
            return BTS_NAVIGATION_TIMED_OUT;
    }
    return BTS_NAVIGATION_INTERNAL_ERROR;
}

inline BtsNavigationEngineAgentState convertAgentState(NavigationEngineAgentState state) noexcept {
    switch (state) {
        case NavigationEngineAgentState::unknown:
            return BTS_NAVIGATION_ENGINE_AGENT_UNKNOWN;
        case NavigationEngineAgentState::idle:
            return BTS_NAVIGATION_ENGINE_AGENT_IDLE;
        case NavigationEngineAgentState::awaitingPath:
            return BTS_NAVIGATION_ENGINE_AGENT_AWAITING_PATH;
        case NavigationEngineAgentState::moving:
            return BTS_NAVIGATION_ENGINE_AGENT_MOVING;
        case NavigationEngineAgentState::traversing:
            return BTS_NAVIGATION_ENGINE_AGENT_TRAVERSING;
        case NavigationEngineAgentState::succeeded:
            return BTS_NAVIGATION_ENGINE_AGENT_SUCCEEDED;
        case NavigationEngineAgentState::failed:
            return BTS_NAVIGATION_ENGINE_AGENT_FAILED;
        case NavigationEngineAgentState::cancelled:
            return BTS_NAVIGATION_ENGINE_AGENT_CANCELLED;
    }
    return BTS_NAVIGATION_ENGINE_AGENT_UNKNOWN;
}

inline NavigationAgentSettings engineAgentSettings(const NavigationAgentProfile& profile,
                                                   MovementControllerSettings movement) {
    NavigationAgentSettings settings;
    settings.body.radius = profile.radius;
    settings.body.height = profile.height;
    settings.motion.maximumSpeed = profile.maximumSpeed;
    settings.motion.maximumAcceleration = profile.maximumAcceleration;
    settings.motion.maximumDeceleration = profile.maximumDeceleration;
    settings.motion.maximumJerk = profile.maximumJerk;
    settings.motion.maximumTurnRateRadians = profile.maximumTurnRateRadians;
    settings.motion.moveOnlyInFacingDirection = profile.moveOnlyInFacingDirection;
    settings.domains = profile.domains;
    settings.actions = profile.actions;
    settings.tracking = std::move(movement);
    return settings;
}

inline void copyMovement(const MovementCommand& command, BtsMovementCommand& output) {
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

inline void copyFrame(const NavigationEngineFrame& frame, BtsNavigationEngineFrame& output) {
    output.agent = convertHandle(frame.agent);
    output.request_id = frame.request;
    output.state = convertAgentState(frame.state);
    output.path_status = convertPathStatus(frame.pathStatus);
    copyMovement(frame.movement, output.movement);
    output.destination = convert(frame.destination);
    output.segment_index = static_cast<uint64_t>(frame.segmentIndex);
    output.segment_count = static_cast<uint64_t>(frame.segmentCount);
    output.has_transition = frame.traversal ? 1U : 0U;
    if (hasField(&output, offsetof(BtsNavigationEngineFrame, progress), sizeof(output.progress))) {
        output.progress.struct_size = sizeof(BtsMovementProgress);
        output.progress.struct_version = BTS_NATIVE_STRUCT_VERSION_1;
        output.progress.path_point_index = static_cast<uint64_t>(frame.progress.pathPointIndex);
        output.progress.seconds_without_progress = frame.progress.secondsWithoutProgress;
        output.progress.reference_remaining_distance = frame.progress.referenceRemainingDistance;
        output.progress.status = frame.progress.status == NavigationProgressStatus::stalled
                                     ? BTS_NAVIGATION_STALLED
                                     : BTS_NAVIGATION_PROGRESSING;
    }
}

} // namespace beyond_the_stars::ffi_detail
