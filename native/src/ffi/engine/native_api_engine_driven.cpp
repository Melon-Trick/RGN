#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/ffi/abi/structure_sizes.h>
#include <beyond_the_stars/ffi/agents/native_api_driven_shared.h>
#include <beyond_the_stars/ffi/engine/engine_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/engine/native_api_engine_shared.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/motion/native_api_schedule_shared.h>
#include <beyond_the_stars/motion/control/navigation_driven_motion.h>
#include <beyond_the_stars/native_api.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string_view>
using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_driven_step(BtsNavigationEngine* engine,
                                  const BtsNavigationEngineHandle* agent,
                                  const BtsDrivenInput* input,
                                  float dt,
                                  BtsNavigationEngineFrame* frame,
                                  BtsDrivenMovement* movement) {
    if (!engine || !engine->value || !agent || !agentHandle(*agent).valid()
        || !validStructure(input, sizeof(*input)) || input->controller || !std::isfinite(dt)
        || dt <= 0 || !validStructure(frame, engineFrameSize)
        || !validStructure(movement, sizeof(*movement)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid engine model step");
    return protect([&]() -> BtsNavigationStatus {
        const auto observed = drivenForecast(input, false);
        if (!observed)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid engine model observation");
        const auto result = engine->value->drive(agentHandle(*agent), *observed, dt);
        if (result.state == NavigationEngineAgentState::unknown)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "unknown engine model agent");
        copyFrame(result, *frame);
        *movement = encodeDriven(result.driven.value_or(NavigationDrivenMovement{}));
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_driven_schedule(const BtsNavigationEngine* engine,
                                      const BtsNavigationEngineHandle* agent,
                                      const BtsDrivenInput* input,
                                      const BtsMotionScheduleSettings* settings,
                                      BtsTimedPoint* points,
                                      uint64_t capacity,
                                      BtsDrivenScheduleInfo* output) {
    if (!engine || !engine->value || !agent || !agentHandle(*agent).valid()
        || !validStructure(input, sizeof(*input)) || input->controller
        || !motionScheduleSettings(settings) || (!points && capacity)
        || !validStructure(output, sizeof(*output)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid engine model preview");
    return protect([&]() -> BtsNavigationStatus {
        const auto observed = drivenForecast(input, false);
        if (!observed)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid engine preview observation");
        const auto result = engine->value->drivenReservationTrajectory(
            agentHandle(*agent), *observed, *motionScheduleSettings(settings));
        return copyDrivenSchedule(result, points, capacity, output);
    });
}
