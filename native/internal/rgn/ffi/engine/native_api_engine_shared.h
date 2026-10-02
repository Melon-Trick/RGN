#pragma once
#include <rgn/engine/navigation_engine_settings.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/motion/motion_conversion.h>
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/following/navigation_progress_monitor.h>
#include <rgn/native_api.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <cstddef>
#include <cstdint>
#include <utility>

namespace rgn::ffi_detail {

inline NavigationEngineAgentHandle agentHandle(RgnNavigationEngineHandle handle) noexcept {
    return {handle.index, handle.generation};
}

inline NavigationRegionHandle regionHandle(RgnNavigationEngineHandle handle) noexcept {
    return {handle.index, handle.generation};
}

template <typename Handle>
RgnNavigationEngineHandle convertHandle(Handle handle) noexcept {
    return {handle.index(), handle.generation()};
}

inline RgnNavigationStatus convertEngineStatus(NavigationEngineStatus status) noexcept {
    switch (status) {
        case NavigationEngineStatus::success:
            return RGN_NAVIGATION_SUCCESS;
        case NavigationEngineStatus::invalidInput:
        case NavigationEngineStatus::notFound:
            return RGN_NAVIGATION_INVALID_ARGUMENT;
        case NavigationEngineStatus::buildFailed:
            return RGN_NAVIGATION_BUILD_FAILED;
        case NavigationEngineStatus::registrationFailed:
            return RGN_NAVIGATION_INTERNAL_ERROR;
        case NavigationEngineStatus::noRoute:
            return RGN_NAVIGATION_NO_PATH;
        case NavigationEngineStatus::cancelled:
            return RGN_NAVIGATION_CANCELLED;
        case NavigationEngineStatus::budgetExceeded:
            return RGN_NAVIGATION_BUDGET_EXCEEDED;
    }
    return RGN_NAVIGATION_INTERNAL_ERROR;
}

inline RgnNavigationStatus convertPathStatus(PathStatus status) noexcept {
    switch (status) {
        case PathStatus::success:
        case PathStatus::partial:
            return RGN_NAVIGATION_SUCCESS;
        case PathStatus::noPath:
        case PathStatus::staleVolume:
            return RGN_NAVIGATION_NO_PATH;
        case PathStatus::invalidRequest:
            return RGN_NAVIGATION_INVALID_ARGUMENT;
        case PathStatus::budgetExceeded:
            return RGN_NAVIGATION_BUDGET_EXCEEDED;
        case PathStatus::cancelled:
            return RGN_NAVIGATION_CANCELLED;
        case PathStatus::timedOut:
            return RGN_NAVIGATION_TIMED_OUT;
    }
    return RGN_NAVIGATION_INTERNAL_ERROR;
}

inline RgnNavigationEngineAgentState convertAgentState(NavigationEngineAgentState state) noexcept {
    switch (state) {
        case NavigationEngineAgentState::unknown:
            return RGN_NAVIGATION_ENGINE_AGENT_UNKNOWN;
        case NavigationEngineAgentState::idle:
            return RGN_NAVIGATION_ENGINE_AGENT_IDLE;
        case NavigationEngineAgentState::awaitingPath:
            return RGN_NAVIGATION_ENGINE_AGENT_AWAITING_PATH;
        case NavigationEngineAgentState::moving:
            return RGN_NAVIGATION_ENGINE_AGENT_MOVING;
        case NavigationEngineAgentState::traversing:
            return RGN_NAVIGATION_ENGINE_AGENT_TRAVERSING;
        case NavigationEngineAgentState::succeeded:
            return RGN_NAVIGATION_ENGINE_AGENT_SUCCEEDED;
        case NavigationEngineAgentState::failed:
            return RGN_NAVIGATION_ENGINE_AGENT_FAILED;
        case NavigationEngineAgentState::cancelled:
            return RGN_NAVIGATION_ENGINE_AGENT_CANCELLED;
    }
    return RGN_NAVIGATION_ENGINE_AGENT_UNKNOWN;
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

inline void copyFrame(const NavigationEngineFrame& frame, RgnNavigationEngineFrame& output) {
    output.agent = convertHandle(frame.agent);
    output.request_id = frame.request;
    output.state = convertAgentState(frame.state);
    output.path_status = convertPathStatus(frame.pathStatus);
    copyMovement(frame.movement, output.movement);
    output.destination = convert(frame.destination);
    output.segment_index = static_cast<uint64_t>(frame.segmentIndex);
    output.segment_count = static_cast<uint64_t>(frame.segmentCount);
    output.has_transition = frame.traversal ? 1U : 0U;
    if (hasField(&output, offsetof(RgnNavigationEngineFrame, progress), sizeof(output.progress))) {
        output.progress.struct_size = sizeof(RgnMovementProgress);
        output.progress.struct_version = RGN_NATIVE_STRUCT_VERSION_1;
        output.progress.path_point_index = static_cast<uint64_t>(frame.progress.pathPointIndex);
        output.progress.seconds_without_progress = frame.progress.secondsWithoutProgress;
        output.progress.reference_remaining_distance = frame.progress.referenceRemainingDistance;
        output.progress.status = frame.progress.status == NavigationProgressStatus::stalled
                                     ? RGN_NAVIGATION_STALLED
                                     : RGN_NAVIGATION_PROGRESSING;
    }
}

} // namespace rgn::ffi_detail
