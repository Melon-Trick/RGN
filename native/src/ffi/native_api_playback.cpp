#include <beyond_the_stars/engine/navigation_playback.h>
#include <beyond_the_stars/ffi/native_api_engine_shared.h>
#include <beyond_the_stars/ffi/native_api_internal.h>
#include <beyond_the_stars/ffi/native_api_schedule_shared.h>
#include <beyond_the_stars/motion/actions/navigation_action_system.h>
#include <beyond_the_stars/native_api.h>

#include <cmath>
#include <memory>
#include <utility>

struct BtsNavigationPlayback {
    std::unique_ptr<beyond_the_stars::NavigationPlayback> value;
};
using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_playback_schedule(const BtsNavigationPlayback* playback,
                                 const BtsMovementState* initial,
                                 const BtsMotionScheduleSettings* settings,
                                 BtsActionPredictionCallback predict,
                                 void* userData,
                                 BtsTimedPoint* points,
                                 uint64_t capacity,
                                 uint64_t* count,
                                 BtsMovementState* terminal,
                                 uint64_t* steps,
                                 uint32_t* status) {
    const auto config = motionScheduleSettings(settings);
    if (!playback || !playback->value || !validStructure(initial, movementStateSize) || !config
        || !count || !steps || !status || !validStructure(terminal, movementStateSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid playback forecast");
    if (!points || capacity < config->maximumSteps + 2)
        return fail(BTS_NAVIGATION_BUDGET_EXCEEDED, "playback forecast capacity");
    return protect([&]() -> BtsNavigationStatus {
        NavigationActionPredictor predictor;
        if (predict)
            predictor = [=](const NavigationPendingAction& pending,
                            const MovementState& observed,
                            float dt) -> std::optional<NavigationActionPrediction> {
                const BtsNavigationAction request{pending};
                BtsMovementState input = BTS_MOVEMENT_STATE_INIT;
                BtsMovementState output = BTS_MOVEMENT_STATE_INIT;
                copyMovementState(observed, input);
                uint32_t complete{};
                if (predict(userData, &request, &input, dt, &output, &complete)
                        != BTS_NAVIGATION_SUCCESS
                    || complete > 1 || !validStructure(&output, movementStateSize))
                    return {};
                return NavigationActionPrediction{convertMovementState(output), complete != 0};
            };
        const auto result =
            playback->value->schedule(convertMovementState(*initial), *config, predictor);
        *count = result.points.size();
        *steps = result.steps;
        *status = static_cast<uint32_t>(result.status);
        copyMovementState(result.terminal, *terminal);
        for (std::size_t i = 0; i < result.points.size(); ++i)
            points[i] = {convert(result.points[i].position), 0, result.points[i].seconds};
        return BTS_NAVIGATION_SUCCESS;
    });
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_capture_playback(const BtsNavigationEngine* engine,
                                       const BtsNavigationEngineHandle* agent,
                                       BtsNavigationPlayback** output) {
    if (output)
        *output = nullptr;
    if (!engine || !engine->value || !agent || !output || !agentHandle(*agent).valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid playback capture");
    return protect([&]() -> BtsNavigationStatus {
        auto value = engine->value->snapshotPlayback(agentHandle(*agent));
        if (!value)
            return fail(BTS_NAVIGATION_NOT_SUPPORTED,
                        "installed agent cannot be captured for isolated playback");
        *output = new BtsNavigationPlayback{std::move(value)};
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_navigation_playback_destroy(BtsNavigationPlayback* playback) {
    delete playback;
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_playback_update(BtsNavigationPlayback* playback,
                               const BtsMovementState* state,
                               float dt,
                               BtsNavigationEngineFrame* output) {
    if (!playback || !playback->value || !validStructure(state, movementStateSize)
        || !validStructure(output, engineFrameSize) || !std::isfinite(dt) || dt <= 0
        || !convertMovementState(*state).valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid playback update");
    return protect([&] {
        copyFrame(playback->value->update(convertMovementState(*state), dt), *output);
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_playback_status(
    const BtsNavigationPlayback* playback, BtsNavigationEngineFrame* output) {
    if (!playback || !playback->value || !validStructure(output, engineFrameSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid playback status");
    return protect([&] {
        copyFrame(playback->value->status(), *output);
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_playback_capture_action(
    const BtsNavigationPlayback* playback, BtsNavigationAction** output) {
    if (output)
        *output = nullptr;
    if (!playback || !playback->value || !output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid playback action capture");
    return protect([&]() -> BtsNavigationStatus {
        auto value = playback->value->pendingAction();
        if (!value)
            return fail(BTS_NAVIGATION_NOT_READY, "no pending playback action");
        *output = new BtsNavigationAction{std::move(*value)};
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_playback_complete_action(BtsNavigationPlayback* playback,
                                        uint64_t execution,
                                        uint64_t request,
                                        BtsNavigationActionOutcome outcome) {
    if (!playback || !playback->value || outcome > BTS_ACTION_FAILED)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid playback acknowledgement");
    return protect([&]() -> BtsNavigationStatus {
        const auto state = outcome == BTS_ACTION_SUCCEEDED ? NavigationActionStatus::succeeded
                                                           : NavigationActionStatus::failed;
        return playback->value->completeAction(execution, request, state)
                   ? BTS_NAVIGATION_SUCCESS
                   : fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                          "stale or foreign playback acknowledgement");
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_playback_motion_plan(const BtsNavigationPlayback* playback, BtsMotionPlan** output) {
    if (output)
        *output = nullptr;
    if (!playback || !playback->value || !output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid playback plan capture");
    return protect([&]() -> BtsNavigationStatus {
        auto plan = playback->value->motionPlan();
        if (!plan)
            return fail(BTS_NAVIGATION_NOT_READY, "playback has no motion plan");
        *output = new BtsMotionPlan{std::move(*plan)};
        return BTS_NAVIGATION_SUCCESS;
    });
}
