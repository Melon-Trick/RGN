
#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/engine/plugins/plugin_motion_model.h>
#include <rgn/engine/world/volume_registry.h>
#include <rgn/ffi/coordination/native_api_coordination_internal.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/engine/engine_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/motion/motion_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/motion/native_motion_model_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/queries/policy_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/motion/actions/navigation_action_system.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_action.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/navigation_planner.h>
#include <rgn/planning/core/navigation_query_policy.h>
#include <rgn/test/counted_motion_model.h>
#include <rgn/test/driven_receipt_transport.h>
#include <rgn/world/geometry/trajectory_constraint.h>
#include <rgn/world/geometry/triangle_soup.h>
#include <rgn/world/volume/volume.h>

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

using namespace rgn;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
TrajectoryConstraintStamp preparedActionStamp(const NavigationEngine& engine,
                                              NavigationEngineAgentHandle agent,
                                              std::size_t segment) {
    const auto plan = engine.motionPlan(agent);
    require(plan.has_value(), "C receipt reference plan");
    const auto leaf = plan->segment(segment);
    const auto stamp = leaf ? leaf->constraintStamp() : std::nullopt;
    require(stamp.has_value(), "C receipt reference segment stamp");
    return *stamp;
}
bool matchesStamp(const RgnDrivenStepReceipt& receipt, const TrajectoryConstraintStamp& expected) {
    return receipt.has_constraint == 1 && !receipt.reserved
           && receipt.constraint.domain == expected.domain.value()
           && receipt.constraint.source == expected.source
           && receipt.constraint.revision == expected.revision;
}
void compareCapturedForecasts() {
    RgnMovementState terminal{sizeof(RgnMovementState),
                              1,
                              {10, 0, 0},
                              {},
                              {},
                              {1, 0, 0},
                              {0, 0, 1},
                              RGN_NAVIGATION_SUPPORT_UNKNOWN};
    const std::array oldPoints{RgnTimedPoint{{0, 0, 0}, 0, 0},
                               RgnTimedPoint{{10, 0, 0}, 0, 10},
                               RgnTimedPoint{{10, 0, 0}, 0, 11}};
    const std::array nextPoints{RgnTimedPoint{{0, 0, 0}, 0, 0},
                                RgnTimedPoint{{10, 0, 0}, 0, 5},
                                RgnTimedPoint{{10, 0, 0}, 0, 6}};
    const std::array stamps{RgnTrajectoryConstraintStamp{navigation_domains::volume.value(), 7, 1},
                            RgnTrajectoryConstraintStamp{navigation_domains::volume.value(), 7, 1}};
    const RgnReservationRecoverySchedule oldSchedule{0, 3, 10, terminal},
        nextSchedule{0, 3, 5, terminal};
    RgnTrafficForecast current{sizeof(RgnTrafficForecast),
                               1,
                               RGN_PATH_SUCCESS,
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
    RgnNavigationQueryPolicy policy{std::make_shared<NavigationQueryCallbacks>()};
    RgnTrafficSettings settings = RGN_TRAFFIC_SETTINGS_INIT;
    settings.minimum_gain_seconds = 1;
    settings.minimum_gain_ratio = .1;
    settings.maximum_forecast_steps = 10;
    RgnTrafficInfo info = RGN_TRAFFIC_INFO_INIT;
    require(rgn_traffic_compare_forecasts(&current, &candidate, &policy, &settings, nullptr, &info)
                    == RGN_NAVIGATION_SUCCESS
                && info.decision == RGN_TRAFFIC_REPLACED && info.current_seconds == 10
                && info.candidate_seconds == 5 && info.forecast_steps == 15,
            "C shared individual forecast comparison");
    const auto saved = info;
    candidate.reserved = 1;
    require(rgn_traffic_compare_forecasts(&current, &candidate, &policy, &settings, nullptr, &info)
                    == RGN_NAVIGATION_INVALID_ARGUMENT
                && info.struct_size == saved.struct_size
                && info.struct_version == saved.struct_version && info.decision == saved.decision
                && info.status == saved.status && info.current_seconds == saved.current_seconds
                && info.candidate_seconds == saved.candidate_seconds
                && info.forecast_steps == saved.forecast_steps,
            "C malformed forecast preserves output");
    candidate.reserved = 0;
    candidate.destination.x = 11;
    require(rgn_traffic_compare_forecasts(&current, &candidate, &policy, &settings, nullptr, &info)
                    == RGN_NAVIGATION_SUCCESS
                && info.status == RGN_PATH_INVALID_REQUEST && info.decision == RGN_TRAFFIC_FAILED,
            "C different destination cannot replace route");
}
void reservedWorkTransport(const RgnDrivenInput& source) {
    const auto baseline = snapshotMotionController(*source.controller->value);
    require(baseline.has_value(), "C work snapshot");
    GroundVehicleMotionModel delegate;
    auto counter = std::make_shared<test::CountedMotionModel>(delegate);
    RgnMotionModel model{counter};
    auto settings = *source.settings;
    settings.parking_enabled = 0;
    auto input = source;
    input.model = &model;
    input.settings = &settings;
    RgnReservations reservations{std::make_shared<NavigationReservations>()};
    require(reservations.value->advance(1, 0) == ReservationStatus::success, "C work clock");
    const RgnDrivenReservationBody body{2, 1, 1, {}};
    RgnReservedDrivenMovement output{};
    output.struct_size = sizeof(output);
    output.struct_version = 1;
    require(rgn_driven_reserved_step(&input, &reservations, &body, .02F, &output)
                    == RGN_NAVIGATION_SUCCESS
                && output.reservation.status == RGN_RESERVATION_STALE
                && output.driven.movement.valid == 0 && output.waiting == 0,
            "C domain refusal returns no applicable body");
    const auto before = baseline->progress(), after = source.controller->value->progress();
    require(before.status == after.status && before.pathPointIndex == after.pathPointIndex
                && before.secondsWithoutProgress == after.secondsWithoutProgress,
            "C work receipt preserves controller progress");
    require(counter->calls() > 0, "C refused call actually evaluated the model");
    std::cout << "C_reserved_work actual=" << counter->calls()
              << " reported=" << output.driven.model_steps << '\n';
    require(output.driven.model_steps == counter->calls(),
            "C refusal must encode spent model work");
    const auto beforeReceipt = counter->calls();
    RgnDrivenStepReceipt receipt = RGN_DRIVEN_STEP_RECEIPT_INIT;
    receipt.present = receipt.has_constraint = 1;
    require(
        rgn_driven_reserved_step_with_receipt(&input, &reservations, &body, .02F, &output, &receipt)
                == RGN_NAVIGATION_SUCCESS
            && output.reservation.status == RGN_RESERVATION_STALE && !output.driven.movement.valid
            && !receipt.present && !receipt.has_constraint
            && output.driven.model_steps == counter->calls() - beforeReceipt,
        "C spent work on a reserved refusal never publishes a receipt");
    std::cout << "C_receipt_reserved_refusal work=" << output.driven.model_steps << " present=0\n";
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
        RgnMovementController controller{{}, std::make_unique<MovementController>()};
        require(controller.value->setMotionPlan(MotionPlan::buildConstrained(path, support, 1)),
                "plan");
        RgnMotionModel model{std::make_shared<GroundVehicleMotionModel>()};
        const RgnMotionDriverSettings driver = RGN_MOTION_DRIVER_SETTINGS_INIT;
        RgnDrivenSettings config{sizeof(RgnDrivenSettings),
                                 1,
                                 driver,
                                 plugin_detail::convert(NavigationMotionEnvironment{}),
                                 1,
                                 .001F,
                                 .001F,
                                 nullptr,
                                 nullptr};
        NavigationMotionStep initialMotion;
        initialMotion.state.transform.translation = {-4, 0, 0};
        RgnDrivenState observed{sizeof(RgnDrivenState),
                                1,
                                plugin_detail::convert(initialMotion),
                                plugin_detail::convert(NavigationMotionControl{}),
                                {},
                                0};
        RgnDrivenInput input{sizeof(RgnDrivenInput), 1, &controller, &model, &config, &observed};
        reservedWorkTransport(input);
        test::drivenReceiptControllerContracts(support, config);
        RgnDrivenMovement output{};
        output.struct_size = sizeof(output);
        output.struct_version = 1;
        output.model_steps = 987;
        std::array<std::byte, sizeof(output)> original{};
        std::memcpy(original.data(), &output, sizeof(output));
        config.parking_enabled = 2;
        const auto refused = rgn_driven_step(&input, .02F, &output);
        std::array<std::byte, sizeof(output)> after{};
        std::memcpy(after.data(), &output, sizeof(output));
        require(refused == RGN_NAVIGATION_INVALID_ARGUMENT && after == original,
                "invalid bool preserves output");
        config.parking_enabled = 1;
        observed.motion.state.struct_version = 99;
        require(rgn_driven_step(&input, .02F, &output) == RGN_NAVIGATION_INVALID_ARGUMENT,
                "nested state descriptor");
        observed.motion.state.struct_version = 1;
        observed.motion.stalled = 2;
        require(rgn_driven_step(&input, .02F, &output) == RGN_NAVIGATION_INVALID_ARGUMENT,
                "nested motion bool");
        observed.motion.stalled = 0;
        observed.support = 99;
        require(rgn_driven_step(&input, .02F, &output) == RGN_NAVIGATION_INVALID_ARGUMENT,
                "support enum");
        observed.support = 0;
        config.struct_size = 104;
        require(rgn_driven_step(&input, .02F, &output) == RGN_NAVIGATION_SUCCESS,
                "legacy physical settings prefix remains accepted");
        for (const auto size : {105U, 111U, 112U, 119U}) {
            config.struct_size = size;
            std::memcpy(original.data(), &output, sizeof(output));
            require(rgn_driven_step(&input, .02F, &output) == RGN_NAVIGATION_INVALID_ARGUMENT,
                    "partial action callback tail rejected");
            std::memcpy(after.data(), &output, sizeof(output));
            require(after == original, "partial tail refusal preserves output");
        }
        config.struct_size = sizeof(config);
        std::size_t callbacks{};
        config.action_context = &callbacks;
        config.action_prediction = [](void* context,
                                      const RgnNavigationAction*,
                                      const RgnDrivenState* initial,
                                      float,
                                      RgnDrivenState* proposal,
                                      uint32_t* complete) -> RgnNavigationStatus {
            ++*static_cast<std::size_t*>(context);
            *proposal = *initial;
            proposal->motion.state.gear = 3;
            proposal->motion.state.engine_speed_radians = 123.F;
            proposal->motion.state.angular_velocity = {0, 0, .5F};
            proposal->control.throttle = .4F;
            *complete = 1;
            return RGN_NAVIGATION_SUCCESS;
        };
        RgnNavigationEngine engine{std::make_unique<NavigationEngine>()};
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
        const RgnNavigationEngineHandle handle{agent->index(), agent->generation()};
        RgnNavigationEngineFrame frame = RGN_NAVIGATION_ENGINE_FRAME_INIT;
        auto engineInput = input;
        engineInput.controller = nullptr;
        RgnDrivenStepReceipt receipt = RGN_DRIVEN_STEP_RECEIPT_INIT;
        receipt.present = receipt.has_constraint = 1;
        for (int i = 0; i < 16 && callbacks == 0; ++i)
            require(rgn_navigation_engine_driven_step_with_receipt(
                        &engine, &handle, &engineInput, .02F, &frame, &output, &receipt)
                        == RGN_NAVIGATION_SUCCESS,
                    "public C full-state callback step");
        require(callbacks == 1 && output.next.motion.state.gear == 3
                    && output.next.motion.state.engine_speed_radians == 123.F
                    && output.next.motion.state.angular_velocity.z == .5F
                    && output.next.control.throttle == .4F && receipt.present
                    && receipt.has_constraint
                    && receipt.origin == RGN_DRIVEN_STEP_ACTION_PREDICTION,
                "C callback preserves complete body state and actual action producer");
        const auto completedPending = engine.value->pendingAction(*agent);
        require(completedPending
                    && matchesStamp(
                        receipt,
                        preparedActionStamp(*engine.value, *agent, completedPending->segmentIndex)),
                "C action receipt encodes all native prepared stamp fields");
        struct InterruptionContext {
            uint32_t outcome{};
            bool braking{};
            std::size_t calls{};
        } interruption;
        config.action_context = &interruption;
        config.action_prediction = [](void* context,
                                      const RgnNavigationAction* pending,
                                      const RgnDrivenState* initial,
                                      float,
                                      RgnDrivenState* proposal,
                                      uint32_t* outcome) -> RgnNavigationStatus {
            auto& state = *static_cast<InterruptionContext*>(context);
            RgnNavigationActionInfo actionInfo = RGN_NAVIGATION_ACTION_INFO_INIT;
            RgnMotionPlanActionInfo traversal = RGN_MOTION_PLAN_ACTION_INFO_INIT;
            if (rgn_navigation_action_get_info(pending, &actionInfo, &traversal)
                != RGN_NAVIGATION_SUCCESS)
                return RGN_NAVIGATION_INVALID_ARGUMENT;
            state.braking = actionInfo.braking_requested != 0;
            ++state.calls;
            *proposal = *initial;
            *outcome = state.outcome;
            return RGN_NAVIGATION_SUCCESS;
        };
        require(engine.value->navigate(*agent, {-4, 0, 0}, {2, 0, 0}).pathStatus
                    == PathStatus::success,
                "C interrupted reset route");
        for (int i = 0; i < 16 && !engine.value->pendingAction(*agent); ++i)
            require(rgn_navigation_engine_driven_step(
                        &engine, &handle, &engineInput, .02F, &frame, &output)
                        == RGN_NAVIGATION_SUCCESS,
                    "C interrupted approach");
        const auto pending = engine.value->pendingAction(*agent);
        require(pending.has_value(), "C interrupted action engaged");
        const auto interruptionStamp =
            preparedActionStamp(*engine.value, *agent, pending->segmentIndex);
        interruption.outcome = 3;
        require(rgn_navigation_engine_driven_step_with_receipt(
                    &engine, &handle, &engineInput, .02F, &frame, &output, &receipt)
                        == RGN_NAVIGATION_SUCCESS
                    && !output.movement.valid && !receipt.present && !receipt.has_constraint,
                "C unknown action outcome rejected");
        require(engine.value->pendingAction(*agent)->execution.elapsedSeconds
                    == pending->execution.elapsedSeconds,
                "C invalid outcome preserves action clock");
        interruption.outcome = RGN_DRIVEN_ACTION_INTERRUPTED;
        require(rgn_navigation_engine_driven_step_with_receipt(
                    &engine, &handle, &engineInput, .02F, &frame, &output, &receipt)
                        == RGN_NAVIGATION_SUCCESS
                    && !output.movement.valid && !interruption.braking && !receipt.present
                    && !receipt.has_constraint,
                "C interruption requires braking intent");
        require(rgn_navigation_engine_set_braking(&engine, &handle, 1) == RGN_NAVIGATION_SUCCESS,
                "C request interruption braking");
        require(rgn_navigation_engine_driven_step_with_receipt(
                    &engine, &handle, &engineInput, .02F, &frame, &output, &receipt)
                        == RGN_NAVIGATION_SUCCESS
                    && output.movement.valid && interruption.braking && receipt.present
                    && matchesStamp(receipt, interruptionStamp)
                    && receipt.origin == RGN_DRIVEN_STEP_ACTION_PREDICTION,
                "C full-body interruption queued");
        const auto beforeAcknowledgement = interruption.calls;
        require(rgn_navigation_engine_driven_step_with_receipt(
                    &engine, &handle, &engineInput, .02F, &frame, &output, &receipt)
                        == RGN_NAVIGATION_SUCCESS
                    && output.status == RGN_DRIVEN_PARKED
                    && engine.value->status(*agent).state == NavigationEngineAgentState::cancelled
                    && interruption.calls == beforeAcknowledgement && receipt.present
                    && matchesStamp(receipt, interruptionStamp)
                    && receipt.origin == RGN_DRIVEN_STEP_OBSERVED_ACTION_ACKNOWLEDGEMENT,
                "C interruption acknowledgement preserves resting observation without callback");
        std::cout << "C_receipt_actions predictions=2 acknowledgements=1 refusals=2\n";
        config.action_prediction = nullptr;
        config.action_context = nullptr;
        auto settings = RgnMotionScheduleSettings RGN_MOTION_SCHEDULE_SETTINGS_INIT;
        settings.time_step = .02F;
        settings.maximum_steps = 4096;
        RgnDrivenScheduleInfo info{};
        info.struct_size = sizeof(info);
        info.struct_version = 1;
        std::array<RgnTimedPoint, 1> points{};
        points[0].seconds = 123;
        require(rgn_driven_schedule(&input, &settings, points.data(), points.size(), &info)
                        == RGN_NAVIGATION_BUDGET_EXCEEDED
                    && info.point_count > 1 && points[0].seconds == 123,
                "capacity probe must not write partial points");
        require(rgn_driven_schedule(&input, &settings, nullptr, 0, &info)
                    == RGN_NAVIGATION_BUDGET_EXCEEDED,
                "null zero-capacity query returns required count");
        require(rgn_driven_step(&input, .02F, &output) == RGN_NAVIGATION_SUCCESS
                    && output.status == RGN_DRIVEN_ADVANCED && output.movement.valid,
                "valid physical step");
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
