#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/ffi/abi/structure_sizes.h>
#include <rgn/ffi/agents/native_api_driven_shared.h>
#include <rgn/ffi/engine/engine_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/engine/native_api_engine_shared.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/motion/native_api_schedule_shared.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/native_api.h>

#include <cmath>
#include <cstdint>
#include <memory>
#include <optional>
#include <string_view>
using namespace rgn;
using namespace rgn::ffi_detail;
namespace {
RgnNavigationStatus drivenEngineStep(RgnNavigationEngine* engine,
                                     const RgnNavigationEngineHandle* agent,
                                     const RgnDrivenInput* input,
                                     float dt,
                                     RgnNavigationEngineFrame* frame,
                                     RgnDrivenMovement* movement,
                                     RgnDrivenStepReceipt* receipt) {
    if (!engine || !engine->value || !agent || !agentHandle(*agent).valid()
        || !validStructure(input, sizeof(*input)) || input->controller || !std::isfinite(dt)
        || dt <= 0 || !validStructure(frame, engineFrameSize)
        || !validStructure(movement, sizeof(*movement)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid engine model step");
    return protect([&]() -> RgnNavigationStatus {
        const auto observed = drivenForecast(input, false);
        if (!observed)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid engine model observation");
        std::optional<NavigationDrivenStepReceipt> prepared;
        const auto result = receipt
                                ? engine->value->drive(agentHandle(*agent), *observed, dt, prepared)
                                : engine->value->drive(agentHandle(*agent), *observed, dt);
        if (result.state == NavigationEngineAgentState::unknown)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "unknown engine model agent");
        copyFrame(result, *frame);
        *movement = encodeDriven(result.driven.value_or(NavigationDrivenMovement{}));
        if (receipt)
            *receipt = prepared ? encodeDrivenReceipt(prepared->origin, prepared->constraint)
                                : encodeDrivenReceipt(std::nullopt);
        return RGN_NAVIGATION_SUCCESS;
    });
}
} // namespace
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_driven_step(RgnNavigationEngine* engine,
                                  const RgnNavigationEngineHandle* agent,
                                  const RgnDrivenInput* input,
                                  float dt,
                                  RgnNavigationEngineFrame* frame,
                                  RgnDrivenMovement* movement) {
    return drivenEngineStep(engine, agent, input, dt, frame, movement, nullptr);
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_driven_step_with_receipt(RgnNavigationEngine* engine,
                                               const RgnNavigationEngineHandle* agent,
                                               const RgnDrivenInput* input,
                                               float dt,
                                               RgnNavigationEngineFrame* frame,
                                               RgnDrivenMovement* movement,
                                               RgnDrivenStepReceipt* receipt) {
    if (!clearDrivenReceipt(receipt))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid engine driven receipt storage");
    return drivenEngineStep(engine, agent, input, dt, frame, movement, receipt);
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_driven_schedule(const RgnNavigationEngine* engine,
                                      const RgnNavigationEngineHandle* agent,
                                      const RgnDrivenInput* input,
                                      const RgnMotionScheduleSettings* settings,
                                      RgnTimedPoint* points,
                                      uint64_t capacity,
                                      RgnDrivenScheduleInfo* output) {
    if (!engine || !engine->value || !agent || !agentHandle(*agent).valid()
        || !validStructure(input, sizeof(*input)) || input->controller
        || !motionScheduleSettings(settings) || (!points && capacity)
        || !validStructure(output, sizeof(*output)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid engine model preview");
    return protect([&]() -> RgnNavigationStatus {
        const auto observed = drivenForecast(input, false);
        if (!observed)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid engine preview observation");
        const auto result = engine->value->drivenReservationTrajectory(
            agentHandle(*agent), *observed, *motionScheduleSettings(settings));
        return copyDrivenSchedule(result, points, capacity, output);
    });
}
