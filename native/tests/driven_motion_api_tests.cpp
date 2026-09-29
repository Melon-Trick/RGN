
#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/engine/plugins/plugin_motion_model.h>
#include <beyond_the_stars/engine/world/volume_registry.h>
#include <beyond_the_stars/ffi/engine/engine_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/motion/motion_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/motion/native_motion_model_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/queries/policy_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/motion/actions/navigation_action_system.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/models/navigation_motion_model.h>
#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/navigation_planner.h>
#include <beyond_the_stars/planning/core/navigation_query_policy.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <exception>
#include <iostream>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string_view>

using namespace beyond_the_stars;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
void compareCapturedForecasts() {
    BtsMovementState terminal{sizeof(BtsMovementState),
                              1,
                              {10, 0, 0},
                              {},
                              {},
                              {1, 0, 0},
                              {0, 0, 1},
                              BTS_NAVIGATION_SUPPORT_UNKNOWN};
    const std::array oldPoints{BtsTimedPoint{{0, 0, 0}, 0, 0},
                               BtsTimedPoint{{10, 0, 0}, 0, 10},
                               BtsTimedPoint{{10, 0, 0}, 0, 11}};
    const std::array nextPoints{BtsTimedPoint{{0, 0, 0}, 0, 0},
                                BtsTimedPoint{{10, 0, 0}, 0, 5},
                                BtsTimedPoint{{10, 0, 0}, 0, 6}};
    const std::array stamps{BtsTrajectoryConstraintStamp{navigation_domains::volume.value(), 7, 1},
                            BtsTrajectoryConstraintStamp{navigation_domains::volume.value(), 7, 1}};
    const BtsReservationRecoverySchedule oldSchedule{0, 3, 10, terminal},
        nextSchedule{0, 3, 5, terminal};
    BtsTrafficForecast current{sizeof(BtsTrafficForecast),
                               1,
                               BTS_PATH_SUCCESS,
                               0,
                               &oldSchedule,
                               oldPoints.data(),
                               3,
                               stamps.data(),
                               2,
                               2,
                               {10, 0, 0}};
    auto candidate = current;
    candidate.schedule = &nextSchedule;
    candidate.points = nextPoints.data();
    BtsNavigationQueryPolicy policy{std::make_shared<NavigationQueryCallbacks>()};
    BtsTrafficSettings settings = BTS_TRAFFIC_SETTINGS_INIT;
    settings.minimum_gain_seconds = 1;
    settings.minimum_gain_ratio = .1;
    settings.maximum_forecast_steps = 10;
    BtsTrafficInfo info = BTS_TRAFFIC_INFO_INIT;
    require(bts_traffic_compare_forecasts(&current, &candidate, &policy, &settings, nullptr, &info)
                    == BTS_NAVIGATION_SUCCESS
                && info.decision == BTS_TRAFFIC_REPLACED && info.current_seconds == 10
                && info.candidate_seconds == 5 && info.forecast_steps == 15,
            "C shared individual forecast comparison");
    const auto saved = info;
    candidate.reserved = 1;
    require(bts_traffic_compare_forecasts(&current, &candidate, &policy, &settings, nullptr, &info)
                    == BTS_NAVIGATION_INVALID_ARGUMENT
                && info.struct_size == saved.struct_size
                && info.struct_version == saved.struct_version && info.decision == saved.decision
                && info.status == saved.status && info.current_seconds == saved.current_seconds
                && info.candidate_seconds == saved.candidate_seconds
                && info.forecast_steps == saved.forecast_steps,
            "C malformed forecast preserves output");
    candidate.reserved = 0;
    candidate.destination.x = 11;
    require(bts_traffic_compare_forecasts(&current, &candidate, &policy, &settings, nullptr, &info)
                    == BTS_NAVIGATION_SUCCESS
                && info.status == BTS_PATH_INVALID_REQUEST && info.decision == BTS_TRAFFIC_FAILED,
            "C different destination cannot replace route");
}
} // namespace
int main() {
    try {
        compareCapturedForecasts();
        const auto volume = Volume::empty({{-12, -8, -3}, {12, 8, 3}}, {.5F, 0});
        require(static_cast<bool>(volume), "volume");
        auto support =
            std::make_shared<VolumeTrajectoryConstraint>(volume.volume->immutableSnapshot());
        Path path;
        path.points = {{{-4, 0, 0}}, {{4, 0, 0}}};
        BtsMovementController controller{std::make_unique<MovementController>()};
        require(controller.value->setMotionPlan(MotionPlan::buildConstrained(path, support, 1)),
                "plan");
        BtsMotionModel model{std::make_shared<GroundVehicleMotionModel>()};
        const BtsMotionDriverSettings driver = BTS_MOTION_DRIVER_SETTINGS_INIT;
        BtsDrivenSettings config{sizeof(BtsDrivenSettings),
                                 1,
                                 driver,
                                 plugin_detail::convert(NavigationMotionEnvironment{}),
                                 1,
                                 .001F,
                                 .001F,
                                 nullptr,
                                 nullptr};
        NavigationMotionStep initial;
        initial.state.transform.translation = {-4, 0, 0};
        BtsDrivenState observed{sizeof(BtsDrivenState),
                                1,
                                plugin_detail::convert(initial),
                                plugin_detail::convert(NavigationMotionControl{}),
                                {},
                                0};
        BtsDrivenInput input{sizeof(BtsDrivenInput), 1, &controller, &model, &config, &observed};
        BtsDrivenMovement output{};
        output.struct_size = sizeof(output);
        output.struct_version = 1;
        output.model_steps = 987;
        std::array<std::byte, sizeof(output)> original{};
        std::memcpy(original.data(), &output, sizeof(output));
        config.parking_enabled = 2;
        const auto refused = bts_driven_step(&input, .02F, &output);
        std::array<std::byte, sizeof(output)> after{};
        std::memcpy(after.data(), &output, sizeof(output));
        require(refused == BTS_NAVIGATION_INVALID_ARGUMENT && after == original,
                "invalid bool preserves output");
        config.parking_enabled = 1;
        observed.motion.state.struct_version = 99;
        require(bts_driven_step(&input, .02F, &output) == BTS_NAVIGATION_INVALID_ARGUMENT,
                "nested state descriptor");
        observed.motion.state.struct_version = 1;
        observed.motion.stalled = 2;
        require(bts_driven_step(&input, .02F, &output) == BTS_NAVIGATION_INVALID_ARGUMENT,
                "nested motion bool");
        observed.motion.stalled = 0;
        observed.support = 99;
        require(bts_driven_step(&input, .02F, &output) == BTS_NAVIGATION_INVALID_ARGUMENT,
                "support enum");
        observed.support = 0;
        config.struct_size = 104;
        require(bts_driven_step(&input, .02F, &output) == BTS_NAVIGATION_SUCCESS,
                "legacy physical settings prefix remains accepted");
        for (const auto size : {105U, 111U, 112U, 119U}) {
            config.struct_size = size;
            std::memcpy(original.data(), &output, sizeof(output));
            require(bts_driven_step(&input, .02F, &output) == BTS_NAVIGATION_INVALID_ARGUMENT,
                    "partial action callback tail rejected");
            std::memcpy(after.data(), &output, sizeof(output));
            require(after == original, "partial tail refusal preserves output");
        }
        config.struct_size = sizeof(config);
        std::size_t callbacks{};
        config.action_context = &callbacks;
        config.action_prediction = [](void* context,
                                      const BtsNavigationAction*,
                                      const BtsDrivenState* initial,
                                      float,
                                      BtsDrivenState* proposal,
                                      uint32_t* complete) -> BtsNavigationStatus {
            ++*static_cast<std::size_t*>(context);
            *proposal = *initial;
            proposal->motion.state.gear = 3;
            proposal->motion.state.engine_speed_radians = 123.F;
            proposal->motion.state.angular_velocity = {0, 0, .5F};
            proposal->control.throttle = .4F;
            *complete = 1;
            return BTS_NAVIGATION_SUCCESS;
        };
        BtsNavigationEngine engine{std::make_unique<NavigationEngine>()};
        const auto left = engine.value->volume(
            TriangleSoup{}, {{-6, -2, -2}, {-2, 2, 2}}, [](auto& b) { b.voxelSize(.5F); });
        const auto right = engine.value->volume(
            TriangleSoup{}, {{0, -2, -2}, {4, 2, 2}}, [](auto& b) { b.voxelSize(.5F); });
        require(left && right, "C callback regions");
        const auto action = NavAction::fromName("test.c-driven-action");
        require(engine.value->registerTraversalAction(
                    action, NavigationActionRegistration::external(2, 10)),
                "C callback registration");
        require(engine.value
                    ->connect(left.region,
                              right.region,
                              [&](auto& b) { b.at({-4, 0, 0}, {2, 0, 0}).action(action); })
                    .has_value(),
                "C callback connection");
        const auto agent = engine.value->agent(
            [&](auto& a) { a.flight().actions({action}).radius(.25F).height(.5F).speed(2); });
        require(agent.has_value()
                    && engine.value->navigate(*agent, {-4, 0, 0}, {2, 0, 0}).pathStatus
                           == PathStatus::success,
                "C callback route");
        const BtsNavigationEngineHandle handle{agent->index(), agent->generation()};
        BtsNavigationEngineFrame frame = BTS_NAVIGATION_ENGINE_FRAME_INIT;
        auto engineInput = input;
        engineInput.controller = nullptr;
        for (int i = 0; i < 16 && callbacks == 0; ++i)
            require(bts_navigation_engine_driven_step(
                        &engine, &handle, &engineInput, .02F, &frame, &output)
                        == BTS_NAVIGATION_SUCCESS,
                    "public C full-state callback step");
        require(callbacks == 1 && output.next.motion.state.gear == 3
                    && output.next.motion.state.engine_speed_radians == 123.F
                    && output.next.motion.state.angular_velocity.z == .5F
                    && output.next.control.throttle == .4F,
                "C callback preserves complete body state");
        struct InterruptionContext {
            uint32_t outcome{};
            bool braking{};
            std::size_t calls{};
        } interruption;
        config.action_context = &interruption;
        config.action_prediction = [](void* context,
                                      const BtsNavigationAction* pending,
                                      const BtsDrivenState* initial,
                                      float,
                                      BtsDrivenState* proposal,
                                      uint32_t* outcome) -> BtsNavigationStatus {
            auto& state = *static_cast<InterruptionContext*>(context);
            BtsNavigationActionInfo actionInfo = BTS_NAVIGATION_ACTION_INFO_INIT;
            BtsMotionPlanActionInfo traversal = BTS_MOTION_PLAN_ACTION_INFO_INIT;
            if (bts_navigation_action_get_info(pending, &actionInfo, &traversal)
                != BTS_NAVIGATION_SUCCESS)
                return BTS_NAVIGATION_INVALID_ARGUMENT;
            state.braking = actionInfo.braking_requested != 0;
            ++state.calls;
            *proposal = *initial;
            *outcome = state.outcome;
            return BTS_NAVIGATION_SUCCESS;
        };
        require(engine.value->navigate(*agent, {-4, 0, 0}, {2, 0, 0}).pathStatus
                    == PathStatus::success,
                "C interrupted reset route");
        for (int i = 0; i < 16 && !engine.value->pendingAction(*agent); ++i)
            require(bts_navigation_engine_driven_step(
                        &engine, &handle, &engineInput, .02F, &frame, &output)
                        == BTS_NAVIGATION_SUCCESS,
                    "C interrupted approach");
        const auto pending = engine.value->pendingAction(*agent);
        require(pending.has_value(), "C interrupted action engaged");
        interruption.outcome = 3;
        require(
            bts_navigation_engine_driven_step(&engine, &handle, &engineInput, .02F, &frame, &output)
                    == BTS_NAVIGATION_SUCCESS
                && !output.movement.valid,
            "C unknown action outcome rejected");
        require(engine.value->pendingAction(*agent)->execution.elapsedSeconds
                    == pending->execution.elapsedSeconds,
                "C invalid outcome preserves action clock");
        interruption.outcome = BTS_DRIVEN_ACTION_INTERRUPTED;
        require(
            bts_navigation_engine_driven_step(&engine, &handle, &engineInput, .02F, &frame, &output)
                    == BTS_NAVIGATION_SUCCESS
                && !output.movement.valid && !interruption.braking,
            "C interruption requires braking intent");
        require(bts_navigation_engine_set_braking(&engine, &handle, 1) == BTS_NAVIGATION_SUCCESS,
                "C request interruption braking");
        require(
            bts_navigation_engine_driven_step(&engine, &handle, &engineInput, .02F, &frame, &output)
                    == BTS_NAVIGATION_SUCCESS
                && output.movement.valid && interruption.braking,
            "C full-body interruption queued");
        const auto beforeAcknowledgement = interruption.calls;
        require(
            bts_navigation_engine_driven_step(&engine, &handle, &engineInput, .02F, &frame, &output)
                    == BTS_NAVIGATION_SUCCESS
                && output.status == BTS_DRIVEN_PARKED
                && engine.value->status(*agent).state == NavigationEngineAgentState::cancelled
                && interruption.calls == beforeAcknowledgement,
            "C interruption acknowledgement preserves resting observation without callback");
        config.action_prediction = nullptr;
        config.action_context = nullptr;
        auto settings = BtsMotionScheduleSettings BTS_MOTION_SCHEDULE_SETTINGS_INIT;
        settings.time_step = .02F;
        settings.maximum_steps = 4096;
        BtsDrivenScheduleInfo info{};
        info.struct_size = sizeof(info);
        info.struct_version = 1;
        std::array<BtsTimedPoint, 1> points{};
        points[0].seconds = 123;
        require(bts_driven_schedule(&input, &settings, points.data(), points.size(), &info)
                        == BTS_NAVIGATION_BUDGET_EXCEEDED
                    && info.point_count > 1 && points[0].seconds == 123,
                "capacity probe must not write partial points");
        require(bts_driven_schedule(&input, &settings, nullptr, 0, &info)
                    == BTS_NAVIGATION_BUDGET_EXCEEDED,
                "null zero-capacity query returns required count");
        require(bts_driven_step(&input, .02F, &output) == BTS_NAVIGATION_SUCCESS
                    && output.status == BTS_DRIVEN_ADVANCED && output.movement.valid,
                "valid physical step");
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
