#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_playback.h>
#include <rgn/ffi/abi/structure_sizes.h>
#include <rgn/ffi/engine/engine_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/engine/native_api_engine_shared.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/motion/actions/native_action_prediction.h>
#include <rgn/ffi/motion/motion_conversion.h>
#include <rgn/ffi/motion/motion_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/motion/native_api_schedule_shared.h>
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/motion/actions/navigation_action_system.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/native_api.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>

struct RgnNavigationPlayback {
    std::unique_ptr<rgn::NavigationPlayback> value;
};
using namespace rgn;
using namespace rgn::ffi_detail;

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_playback_schedule(const RgnNavigationPlayback* playback,
                                 const RgnMovementState* initial,
                                 const RgnMotionScheduleSettings* settings,
                                 RgnActionPredictionCallback predict,
                                 void* userData,
                                 RgnTimedPoint* points,
                                 uint64_t capacity,
                                 uint64_t* count,
                                 RgnMovementState* terminal,
                                 uint64_t* steps,
                                 uint32_t* status) {
    const auto config = motionScheduleSettings(settings);
    if (!playback || !playback->value || !validStructure(initial, movementStateSize) || !config
        || !count || !steps || !status || !validStructure(terminal, movementStateSize))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid playback forecast");
    if (!points || capacity < config->maximumSteps + 2)
        return fail(RGN_NAVIGATION_BUDGET_EXCEEDED, "playback forecast capacity");
    return protect([&]() -> RgnNavigationStatus {
        const auto predictor = actionPredictor(predict, userData);
        const auto result =
            playback->value->schedule(convertMovementState(*initial), *config, predictor);
        *count = result.points.size();
        *steps = result.steps;
        *status = static_cast<uint32_t>(result.status);
        copyMovementState(result.terminal, *terminal);
        for (std::size_t i = 0; i < result.points.size(); ++i)
            points[i] = {convert(result.points[i].position), 0, result.points[i].seconds};
        return RGN_NAVIGATION_SUCCESS;
    });
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_capture_playback(const RgnNavigationEngine* engine,
                                       const RgnNavigationEngineHandle* agent,
                                       RgnNavigationPlayback** output) {
    if (output)
        *output = nullptr;
    if (!engine || !engine->value || !agent || !output || !agentHandle(*agent).valid())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid playback capture");
    return protect([&]() -> RgnNavigationStatus {
        auto value = engine->value->snapshotPlayback(agentHandle(*agent));
        if (!value)
            return fail(RGN_NAVIGATION_NOT_SUPPORTED,
                        "installed agent cannot be captured for isolated playback");
        *output = new RgnNavigationPlayback{std::move(value)};
        return RGN_NAVIGATION_SUCCESS;
    });
}
void RGN_NATIVE_CALL rgn_navigation_playback_destroy(RgnNavigationPlayback* playback) {
    delete playback;
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_playback_update(RgnNavigationPlayback* playback,
                               const RgnMovementState* state,
                               float dt,
                               RgnNavigationEngineFrame* output) {
    if (!playback || !playback->value || !validStructure(state, movementStateSize)
        || !validStructure(output, engineFrameSize) || !std::isfinite(dt) || dt <= 0
        || !convertMovementState(*state).valid())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid playback update");
    return protect([&] {
        copyFrame(playback->value->update(convertMovementState(*state), dt), *output);
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_playback_status(
    const RgnNavigationPlayback* playback, RgnNavigationEngineFrame* output) {
    if (!playback || !playback->value || !validStructure(output, engineFrameSize))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid playback status");
    return protect([&] {
        copyFrame(playback->value->status(), *output);
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_playback_capture_action(
    const RgnNavigationPlayback* playback, RgnNavigationAction** output) {
    if (output)
        *output = nullptr;
    if (!playback || !playback->value || !output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid playback action capture");
    return protect([&]() -> RgnNavigationStatus {
        auto value = playback->value->pendingAction();
        if (!value)
            return fail(RGN_NAVIGATION_NOT_READY, "no pending playback action");
        *output = new RgnNavigationAction{std::move(*value)};
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_playback_complete_action(RgnNavigationPlayback* playback,
                                        uint64_t execution,
                                        uint64_t request,
                                        RgnNavigationActionOutcome outcome) {
    if (!playback || !playback->value || outcome > RGN_ACTION_FAILED)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid playback acknowledgement");
    return protect([&]() -> RgnNavigationStatus {
        const auto state = outcome == RGN_ACTION_SUCCEEDED ? NavigationActionStatus::succeeded
                                                           : NavigationActionStatus::failed;
        return playback->value->completeAction(execution, request, state)
                   ? RGN_NAVIGATION_SUCCESS
                   : fail(RGN_NAVIGATION_INVALID_ARGUMENT,
                          "stale or foreign playback acknowledgement");
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_playback_motion_plan(const RgnNavigationPlayback* playback, RgnMotionPlan** output) {
    if (output)
        *output = nullptr;
    if (!playback || !playback->value || !output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid playback plan capture");
    return protect([&]() -> RgnNavigationStatus {
        auto plan = playback->value->motionPlan();
        if (!plan)
            return fail(RGN_NAVIGATION_NOT_READY, "playback has no motion plan");
        *output = new RgnMotionPlan{std::move(*plan)};
        return RGN_NAVIGATION_SUCCESS;
    });
}
