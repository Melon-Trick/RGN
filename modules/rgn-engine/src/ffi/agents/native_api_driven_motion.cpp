#include <rgn/engine/plugins/plugin_motion_model.h>
#include <rgn/ffi/agents/native_api_driven_shared.h>
#include <rgn/ffi/coordination/native_api_coordination_internal.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/coordination/native_api_reservation_shared.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/motion/motion_conversion.h>
#include <rgn/ffi/motion/motion_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/motion/native_api_schedule_shared.h>
#include <rgn/ffi/motion/native_motion_model_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/control/navigation_reservation_execution.h>
#include <rgn/motion/control/navigation_reservation_recovery.h>
#include <rgn/motion/models/navigation_support_state.h>
#include <rgn/native_api.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string_view>
#include <vector>

using namespace rgn;
using namespace rgn::ffi_detail;
namespace rgn::ffi_detail {
namespace {
std::optional<NavigationDrivenState> decodeDriven(const RgnDrivenState& state) {
    if (!validStructure(&state, sizeof(state))
        || !validStructure(&state.motion, sizeof(state.motion))
        || !validStructure(&state.motion.state, sizeof(state.motion.state))
        || !validStructure(&state.control, sizeof(state.control)) || state.motion.stalled > 1)
        return {};
    NavigationDrivenState result;
    result.motion = {plugin_detail::convert(state.motion.state),
                     convert(state.motion.linear_acceleration),
                     convert(state.motion.angular_acceleration),
                     state.motion.traction_usage,
                     state.motion.rollover_risk,
                     state.motion.stalled != 0};
    result.control = plugin_detail::convert(state.control);
    result.observedAcceleration = convert(state.observed_acceleration);
    result.support = static_cast<NavigationSupportState>(state.support);
    return result.valid() ? std::optional{result} : std::nullopt;
}
} // namespace

std::optional<NavigationDrivenForecast> drivenForecast(const RgnDrivenInput* input,
                                                       bool needsController) {
    if (!validStructure(input, sizeof(*input)) || !input->model || !input->model->value
        || (needsController && !input->controller)
        || (input->controller && !input->controller->value)
        || !validStructure(input->settings, offsetof(RgnDrivenSettings, action_prediction))
        || (input->settings->struct_size != offsetof(RgnDrivenSettings, action_prediction)
            && input->settings->struct_size < sizeof(RgnDrivenSettings))
        || !validStructure(input->observed, sizeof(*input->observed)))
        return {};
    const auto& settings = *input->settings;
    const auto& state = *input->observed;
    if (!validStructure(&settings.driver, sizeof(settings.driver))
        || !validStructure(&settings.environment, sizeof(settings.environment))
        || settings.environment.grounded > 1 || settings.parking_enabled > 1
        || !validStructure(&state.motion, sizeof(state.motion))
        || !validStructure(&state.motion.state, sizeof(state.motion.state))
        || !validStructure(&state.control, sizeof(state.control)) || state.motion.stalled > 1)
        return {};
    NavigationDrivenForecast result;
    result.model = input->model->value;
    result.settings.driver = {settings.driver.horizon,
                              settings.driver.prediction_steps,
                              settings.driver.sweeps,
                              settings.driver.orientation_weight,
                              settings.driver.angular_velocity_weight};
    result.settings.medium(plugin_detail::convert(settings.environment))
        .parking(settings.parking_enabled != 0)
        .parkingThresholds(settings.parking_speed, settings.parking_angular_speed);
    const auto decoded = decodeDriven(state);
    if (!decoded)
        return {};
    result.observed = *decoded;
    if (settings.struct_size >= sizeof(RgnDrivenSettings) && settings.action_prediction) {
        result.settings.actions(
            [predict = settings.action_prediction, context = settings.action_context](
                const NavigationPendingAction& pending,
                const NavigationDrivenState& observed,
                float dt) -> std::optional<NavigationDrivenActionPrediction> {
                const RgnNavigationAction request{pending};
                const auto encoded = encodeDriven(observed);
                auto output = encodeDriven(NavigationDrivenState{});
                uint32_t complete{};
                if (predict(context, &request, &encoded, dt, &output, &complete)
                        != RGN_NAVIGATION_SUCCESS
                    || complete > 2)
                    return {};
                const auto proposed = decodeDriven(output);
                if (!proposed)
                    return {};
                return NavigationDrivenActionPrediction{*proposed, complete == 1, complete == 2};
            });
    }
    if (!result.model->valid() || !result.settings.valid() || !result.observed.valid())
        return {};
    return result;
}
RgnDrivenState encodeDriven(const NavigationDrivenState& state) noexcept {
    return {sizeof(RgnDrivenState),
            1,
            plugin_detail::convert(state.motion),
            plugin_detail::convert(state.control),
            convert(state.observedAcceleration),
            static_cast<uint32_t>(state.support)};
}
RgnDrivenMovement encodeDriven(const NavigationDrivenMovement& movement) noexcept {
    RgnDrivenMovement result{};
    result.struct_size = sizeof(result);
    result.struct_version = 1;
    result.status = static_cast<uint32_t>(movement.status);
    result.next = encodeDriven(movement.next);
    result.movement = RGN_MOVEMENT_COMMAND_INIT;
    copyMovement(movement.movement, result.movement);
    result.model_steps = movement.modelSteps;
    return result;
}
NavigationReservationExecution reservationExecution(const RgnReservations& table,
                                                    const RgnDrivenReservationBody& body) {
    return NavigationReservationExecution{}
        .source(table.value)
        .owner(body.revision, body.identity)
        .body(body.radius, convert(body.center_offset));
}
RgnNavigationStatus copyDrivenSchedule(const NavigationDrivenSchedule& result,
                                       RgnTimedPoint* points,
                                       uint64_t capacity,
                                       RgnDrivenScheduleInfo* output) {
    const auto& schedule = result.schedule;
    *output = {sizeof(*output),
               1,
               static_cast<uint32_t>(schedule.status),
               0,
               schedule.steps,
               result.modelSteps,
               schedule.points.size(),
               encodeDriven(result.terminal)};
    if (capacity < schedule.points.size() || (!points && !schedule.points.empty()))
        return fail(RGN_NAVIGATION_BUDGET_EXCEEDED, "physical preview output capacity");
    if (points)
        for (std::size_t i = 0; i < schedule.points.size(); ++i)
            points[i] = {convert(schedule.points[i].position), 0, schedule.points[i].seconds};
    return RGN_NAVIGATION_SUCCESS;
}
} // namespace rgn::ffi_detail
namespace {
RgnNavigationStatus drivenStep(const RgnDrivenInput* input,
                               float dt,
                               RgnDrivenMovement* output,
                               RgnDrivenStepReceipt* receipt) {
    if (!validStructure(output, sizeof(*output)) || !std::isfinite(dt) || dt <= 0)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid driven step storage or time");
    return protect([&]() -> RgnNavigationStatus {
        const auto source = drivenForecast(input, true);
        if (!source)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT,
                        "invalid physical observation or settings");
        std::optional<NavigationDrivenStepOrigin> origin;
        const auto result = driveMovement(*input->controller->value,
                                          *source->model,
                                          source->settings,
                                          source->observed,
                                          dt,
                                          origin);
        *output = encodeDriven(result);
        if (receipt)
            *receipt = encodeDrivenReceipt(origin);
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus reservedDrivenStep(const RgnDrivenInput* input,
                                       const RgnReservations* table,
                                       const RgnDrivenReservationBody* body,
                                       float dt,
                                       RgnReservedDrivenMovement* output,
                                       RgnDrivenStepReceipt* receipt) {
    if (!validStructure(output, sizeof(*output)) || !table || !table->value || !body
        || !std::isfinite(dt) || dt <= 0)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid reserved physical step");
    return protect([&]() -> RgnNavigationStatus {
        const auto source = drivenForecast(input, true);
        if (!source)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid reserved physical observation");
        std::optional<NavigationDrivenStepOrigin> origin;
        const auto result = executeReservedDrivenMovement(*input->controller->value,
                                                          *source->model,
                                                          source->settings,
                                                          source->observed,
                                                          reservationExecution(*table, *body),
                                                          dt,
                                                          origin);
        RgnReservedDrivenMovement encoded{};
        encoded.struct_size = sizeof(encoded);
        encoded.struct_version = 1;
        encoded.driven = encodeDriven(result.driven);
        encoded.reservation = {sizeof(RgnReservationConflict),
                               1,
                               static_cast<uint32_t>(result.reservation.status),
                               0,
                               result.reservation.otherAgent,
                               result.reservation.seconds};
        encoded.waiting = result.waiting ? 1U : 0U;
        *output = encoded;
        if (receipt)
            *receipt = encodeDrivenReceipt(origin);
        return RGN_NAVIGATION_SUCCESS;
    });
}
} // namespace
extern "C" {
RgnNavigationStatus RGN_NATIVE_CALL rgn_driven_step(const RgnDrivenInput* input,
                                                    float dt,
                                                    RgnDrivenMovement* output) {
    return drivenStep(input, dt, output, nullptr);
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_driven_step_with_receipt(const RgnDrivenInput* input,
                                                                 float dt,
                                                                 RgnDrivenMovement* output,
                                                                 RgnDrivenStepReceipt* receipt) {
    if (!clearDrivenReceipt(receipt))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid driven receipt storage");
    return drivenStep(input, dt, output, receipt);
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_driven_reserved_step(const RgnDrivenInput* input,
                                                             const RgnReservations* table,
                                                             const RgnDrivenReservationBody* body,
                                                             float dt,
                                                             RgnReservedDrivenMovement* output) {
    return reservedDrivenStep(input, table, body, dt, output, nullptr);
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_driven_reserved_step_with_receipt(const RgnDrivenInput* input,
                                      const RgnReservations* table,
                                      const RgnDrivenReservationBody* body,
                                      float dt,
                                      RgnReservedDrivenMovement* output,
                                      RgnDrivenStepReceipt* receipt) {
    if (!clearDrivenReceipt(receipt))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid driven receipt storage");
    return reservedDrivenStep(input, table, body, dt, output, receipt);
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_driven_schedule(const RgnDrivenInput* input,
                                                        const RgnMotionScheduleSettings* settings,
                                                        RgnTimedPoint* points,
                                                        uint64_t capacity,
                                                        RgnDrivenScheduleInfo* output) {
    if (!validStructure(output, sizeof(*output)) || !motionScheduleSettings(settings)
        || (!points && capacity))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid driven preview storage or settings");
    return protect([&]() -> RgnNavigationStatus {
        const auto source = drivenForecast(input, true);
        if (!source)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid physical preview input");
        const auto result = buildDrivenSchedule(*input->controller->value,
                                                *source->model,
                                                source->settings,
                                                source->observed,
                                                *motionScheduleSettings(settings));
        return copyDrivenSchedule(result, points, capacity, output);
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_driven_recover(RgnReservations* table,
                   const RgnDrivenReservationAgent* agents,
                   uint64_t count,
                   const RgnReservationRecoverySettings* settings,
                   RgnReservationRecoveryBuffer* output) {
    const auto config = recoverySettings(settings);
    if (!table || !table->value || !agents || !count || !config || count > config->maximumAgents)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid physical group recovery");
    const auto storage = recoveryBufferStatus(output, count, config->maximumPoints);
    if (storage != RGN_NAVIGATION_SUCCESS)
        return storage;
    return protect([&]() -> RgnNavigationStatus {
        std::vector<NavigationReservationRecoveryAgent> group;
        group.reserve(static_cast<std::size_t>(count));
        for (std::size_t i = 0; i < count; ++i) {
            const auto model = drivenForecast(&agents[i].input, false);
            if (!model || !model->valid())
                return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid physical group member");
            const auto* controller = agents[i].input.controller;
            group.push_back({controller ? controller->value.get() : nullptr,
                             reservationExecution(*table, agents[i].body),
                             {},
                             model});
        }
        const auto result = recoverMotionReservations(*table->value, group, *config);
        if (result.status == PathStatus::success)
            for (std::size_t i = 0; i < count; ++i)
                if (agents[i].input.controller)
                    agents[i].input.controller->value->braking(config->braking);
        copyRecovery(result, *output);
        return RGN_NAVIGATION_SUCCESS;
    });
}
} // extern "C"
