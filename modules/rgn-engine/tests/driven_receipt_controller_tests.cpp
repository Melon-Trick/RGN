#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/engine/plugins/plugin_motion_model.h>
#include <rgn/ffi/coordination/native_api_coordination_internal.h> // IWYU pragma: keep (opaque handle)
#include <rgn/ffi/engine/engine_handles.h>             // IWYU pragma: keep (opaque handle)
#include <rgn/ffi/motion/motion_handles.h>             // IWYU pragma: keep (opaque handle)
#include <rgn/ffi/motion/native_motion_model_handle.h> // IWYU pragma: keep (opaque handle)
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/test/counted_motion_model.h>
#include <rgn/test/driven_receipt_transport.h>
#include <rgn/world/geometry/trajectory_constraint.h>
#include <rgn/world/geometry/triangle_soup.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <tuple>
#include <utility>

namespace rgn::test {
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
template <class Value>
auto bytes(const Value& value) {
    std::array<std::byte, sizeof(Value)> result{};
    std::memcpy(result.data(), &value, sizeof(value));
    return result;
}
RgnDrivenStepReceipt seedReceipt() {
    RgnDrivenStepReceipt result = RGN_DRIVEN_STEP_RECEIPT_INIT;
    result.present = result.has_constraint = 1;
    result.origin = RGN_DRIVEN_STEP_ACTION_PREDICTION;
    result.reserved = 17;
    result.constraint = {7, 11, 13};
    return result;
}
// Independent projection of vector fields: the test must not link to hidden
// FFI helpers. The existing public plugin DTO conversions remain below.
Vec3 vectorValue(RgnVec3 value) noexcept {
    return {value.x, value.y, value.z};
}
RgnNativeApi drivenApi() {
    RgnNativeApi api{};
    api.struct_size = sizeof(api);
    api.struct_version = 1;
    require(rgn_native_get_api(RGN_NATIVE_ABI_VERSION_MAJOR, &api) == RGN_NAVIGATION_SUCCESS,
            "capture the complete driven dispatch");
    return api;
}
auto bodyValues(const RgnDrivenState& body) {
    const auto state = plugin_detail::convert(body.motion.state);
    const auto control = plugin_detail::convert(body.control);
    return std::tuple{state.transform,
                      state.linearVelocity,
                      state.angularVelocity,
                      state.engineSpeedRadians,
                      state.gear,
                      control.throttle,
                      control.brake,
                      control.steering,
                      control.pitch,
                      control.yaw,
                      control.roll,
                      control.lift,
                      vectorValue(body.motion.linear_acceleration),
                      vectorValue(body.motion.angular_acceleration),
                      body.motion.traction_usage,
                      body.motion.rollover_risk,
                      body.motion.stalled,
                      vectorValue(body.observed_acceleration),
                      body.support};
}
auto commandValues(const RgnMovementCommand& c) {
    return std::tuple{vectorValue(c.desired_direction),
                      vectorValue(c.desired_velocity),
                      vectorValue(c.desired_acceleration),
                      vectorValue(c.desired_jerk),
                      vectorValue(c.desired_forward),
                      vectorValue(c.desired_up),
                      vectorValue(c.target),
                      c.desired_speed,
                      c.remaining_distance,
                      c.path_point_index,
                      c.reached_path_end,
                      c.valid};
}
void sameDriven(const RgnDrivenMovement& a, const RgnDrivenMovement& b) {
    require(a.status == b.status && a.model_steps == b.model_steps
                && bodyValues(a.next) == bodyValues(b.next)
                && commandValues(a.movement) == commandValues(b.movement),
            "receipt preserves the entire legacy proposal and model work");
}
std::shared_ptr<const INavigationMotionModel> receiptModel(bool flight) {
    if (!flight)
        return std::make_shared<GroundVehicleMotionModel>();
    // Reuse the free-flight assumptions of the existing Engine receipt cases;
    // this transport contract does not certify gravity compensation or contacts.
    SixDofMotionSettings settings;
    settings.maximumControlTorque = {};
    settings.stallSpeed = 0;
    return std::make_shared<SixDofMotionModel>(settings);
}
struct Fixture {
    RgnMovementController controller{{}, std::make_unique<MovementController>()};
    RgnMotionModel model;
    RgnDrivenSettings settings;
    RgnDrivenState observed;
    RgnDrivenInput input;
    Fixture(std::shared_ptr<const TrajectoryConstraint> support,
            const RgnDrivenSettings& config,
            bool flight,
            bool reverse,
            float offset)
        : model{receiptModel(flight)}, settings(config), observed{},
          input{sizeof(RgnDrivenInput), 1, &controller, &model, &settings, &observed} {
        if (flight) {
            settings.environment.gravity = {};
            settings.environment.fluid_density = 0;
        }
        const float direction = reverse ? -1.F : 1.F;
        Path path;
        path.points = {{{-4 * direction, offset, 0}}, {{4 * direction, offset, 0}}};
        require(controller.value->setMotionPlan(
                    MotionPlan::buildConstrained(path, std::move(support), 1)),
                "receipt fixture plan");
        NavigationMotionStep motion;
        motion.state.transform.translation = path.points.front().position;
        motion.state.transform.forward = {direction, 0, 0};
        observed = {sizeof(RgnDrivenState),
                    1,
                    plugin_detail::convert(motion),
                    plugin_detail::convert(NavigationMotionControl{}),
                    {},
                    0};
    }
};
void ordinaryReceipt(Fixture& f, uint32_t origin) {
    const auto api = drivenApi();
    auto baseline = snapshotMotionController(*f.controller.value);
    require(baseline.has_value(), "receipt baseline controller");
    RgnDrivenMovement legacy{};
    legacy.struct_size = sizeof(legacy);
    legacy.struct_version = 1;
    require(rgn_driven_step(&f.input, .02F, &legacy) == RGN_NAVIGATION_SUCCESS, "legacy step");
    f.controller.value = std::make_unique<MovementController>(std::move(*baseline));
    auto actual = legacy;
    auto receipt = seedReceipt();
    require(api.driven_step_with_receipt(&f.input, .02F, &actual, &receipt)
                == RGN_NAVIGATION_SUCCESS,
            "receipt step");
    sameDriven(legacy, actual);
    require(actual.movement.valid && receipt.present == 1 && receipt.origin == origin
                && !receipt.has_constraint && !receipt.reserved,
            "controller origin without invented stamp");
}
void reservationReceipt(Fixture& f) {
    const auto api = drivenApi();
    auto baseline = snapshotMotionController(*f.controller.value);
    require(baseline.has_value(), "reserved receipt baseline");
    RgnReservations table{std::make_shared<NavigationReservations>()};
    require(table.value->advance(1, 0) == ReservationStatus::success, "receipt reservation clock");
    const auto start = plugin_detail::convert(f.observed.motion.state).transform.translation;
    const std::array points{NavigationTimedPoint{start, 0}, NavigationTimedPoint{start, 2}};
    require(table.value->reserve(1, 1, 1.001F, points).status == ReservationStatus::success,
            "receipt reservation hold");
    const RgnDrivenReservationBody body{1, 1, 1, {}};
    RgnReservedDrivenMovement legacy{};
    legacy.struct_size = sizeof(legacy);
    legacy.struct_version = 1;
    require(rgn_driven_reserved_step(&f.input, &table, &body, .02F, &legacy)
                == RGN_NAVIGATION_SUCCESS,
            "legacy hold");
    f.controller.value = std::make_unique<MovementController>(std::move(*baseline));
    auto actual = legacy;
    auto receipt = seedReceipt();
    require(api.driven_reserved_step_with_receipt(&f.input, &table, &body, .02F, &actual, &receipt)
                == RGN_NAVIGATION_SUCCESS,
            "receipt hold");
    sameDriven(legacy.driven, actual.driven);
    require(legacy.reservation.status == actual.reservation.status && actual.waiting == 1
                && receipt.present == 1 && receipt.origin == RGN_DRIVEN_STEP_RESERVED_HOLD
                && !receipt.has_constraint && actual.driven.model_steps == 0,
            "reserved hold is a distinct producer without model work");
}
class ThrowingModel final : public INavigationMotionModel {
public:
    std::string_view name() const noexcept override {
        return "receipt-throw";
    }
    bool valid() const noexcept override {
        return true;
    }
    NavigationMotionStep step(const NavigationMotionState&,
                              const NavigationMotionControl&,
                              const NavigationMotionEnvironment&,
                              float) const override {
        throw std::runtime_error("receipt model exception");
    }
};
void refusedReceipt(Fixture& f) {
    RgnDrivenMovement output{};
    output.struct_size = sizeof(output);
    output.struct_version = 1;
    output.model_steps = 987;
    const auto saved = bytes(output);
    auto reject = [&](const RgnDrivenInput* input, float dt, RgnDrivenMovement* destination) {
        auto receipt = seedReceipt();
        require(rgn_driven_step_with_receipt(input, dt, destination, &receipt)
                        == RGN_NAVIGATION_INVALID_ARGUMENT
                    && !receipt.present && !receipt.has_constraint && !receipt.reserved
                    && bytes(output) == saved,
                "API refusal clears receipt while preserving primary storage");
    };
    for (float dt : {0.F,
                     -.02F,
                     std::numeric_limits<float>::quiet_NaN(),
                     std::numeric_limits<float>::infinity()})
        reject(&f.input, dt, &output);
    reject(nullptr, .02F, &output);
    reject(&f.input, .02F, nullptr);
    auto invalid = f.input;
    invalid.model = nullptr;
    reject(&invalid, .02F, &output);
    invalid = f.input;
    invalid.controller = nullptr;
    reject(&invalid, .02F, &output);
    f.settings.parking_enabled = 2;
    reject(&f.input, .02F, &output);
    f.settings.parking_enabled = 1;
    auto receipt = seedReceipt();
    receipt.struct_version = 99;
    const auto original = bytes(receipt);
    require(rgn_driven_step_with_receipt(&f.input, .02F, &output, &receipt)
                    == RGN_NAVIGATION_INVALID_ARGUMENT
                && bytes(receipt) == original && bytes(output) == saved,
            "invalid receipt descriptor preserves every output byte");
    receipt = seedReceipt();
    receipt.struct_size = sizeof(receipt) - 1;
    const auto partial = bytes(receipt);
    require(rgn_driven_step_with_receipt(&f.input, .02F, &output, &receipt)
                    == RGN_NAVIGATION_INVALID_ARGUMENT
                && bytes(receipt) == partial && bytes(output) == saved,
            "partial receipt storage preserves every output byte");
    require(rgn_driven_step_with_receipt(&f.input, .02F, &output, nullptr)
                    == RGN_NAVIGATION_INVALID_ARGUMENT
                && bytes(output) == saved,
            "missing receipt cannot mutate the primary output");
}
void extendedReceipt(Fixture& f) {
    struct Extended {
        RgnDrivenStepReceipt receipt;
        std::array<std::byte, 16> tail;
    } buffer{};
    buffer.receipt = seedReceipt();
    buffer.receipt.struct_size = sizeof(buffer);
    buffer.tail.fill(std::byte{0xA5});
    const auto original = buffer.tail;
    RgnDrivenMovement movement{};
    movement.struct_size = sizeof(movement);
    movement.struct_version = 1;
    require(rgn_driven_step_with_receipt(&f.input, .02F, &movement, &buffer.receipt)
                    == RGN_NAVIGATION_SUCCESS
                && buffer.receipt.present && buffer.tail == original,
            "larger receipt storage keeps its unknown tail");
}
void maskedEngineReceipt(const Fixture& f) {
    const auto api = drivenApi();
    RgnNavigationEngine engine{std::make_unique<NavigationEngine>()};
    require(static_cast<bool>(engine.value->volume(
                TriangleSoup{}, {{-12, -8, -3}, {12, 8, 3}}, [](auto& b) { b.voxelSize(.5F); })),
            "masked C receipt world");
    const auto agent =
        engine.value->agent([](auto& a) { a.flight().radius(.25F).height(.5F).speed(2); });
    require(agent.has_value(), "masked C receipt agent");
    const auto start = plugin_detail::convert(f.observed.motion.state).transform.translation;
    const std::array goals{start, start + Vec3{1, 0, 0}};
    require(static_cast<bool>(engine.value->navigateThrough(*agent, start, goals)),
            "masked C receipt route");
    auto input = f.input;
    input.controller = nullptr;
    const RgnNavigationEngineHandle handle{agent->index(), agent->generation()};
    RgnNavigationEngineFrame frame = RGN_NAVIGATION_ENGINE_FRAME_INIT;
    RgnDrivenMovement movement{};
    movement.struct_size = sizeof(movement);
    movement.struct_version = 1;
    auto receipt = seedReceipt();
    require(api.engine_driven_step_with_receipt(
                &engine, &handle, &input, .02F, &frame, &movement, &receipt)
                    == RGN_NAVIGATION_SUCCESS
                && frame.state == RGN_NAVIGATION_ENGINE_AGENT_AWAITING_PATH && !frame.movement.valid
                && movement.movement.valid && !receipt.present && !receipt.has_constraint,
            "C cannot publish a receipt for a facade-suppressed body");
}
void exceptionReceipt(std::shared_ptr<const TrajectoryConstraint> support,
                      const RgnDrivenSettings& settings) {
    ThrowingModel delegate;
    Fixture f(std::move(support), settings, false, false, 0);
    auto counted = std::make_shared<CountedMotionModel>(delegate);
    f.model.value = counted;
    RgnDrivenMovement output{};
    output.struct_size = sizeof(output);
    output.struct_version = 1;
    output.model_steps = 987;
    const auto saved = bytes(output);
    auto receipt = seedReceipt();
    require(rgn_driven_step_with_receipt(&f.input, .02F, &output, &receipt)
                    == RGN_NAVIGATION_INTERNAL_ERROR
                && counted->calls() == 1 && !receipt.present && !receipt.has_constraint
                && bytes(output) == saved,
            "throwing producer is translated without receipt or primary publication");
}
void dispatchReceipt() {
    RgnNativeApi api{};
    api.struct_size = sizeof(api);
    api.struct_version = 1;
    require(rgn_native_get_api(RGN_NATIVE_ABI_VERSION_MAJOR, &api) == RGN_NAVIGATION_SUCCESS
                && api.abi_minor == RGN_NATIVE_ABI_VERSION_MINOR && api.driven_step != nullptr
                && api.driven_schedule != nullptr && api.driven_reserved_step != nullptr
                && api.driven_recover != nullptr && api.engine_model_recover_reservations != nullptr
                && api.engine_model_replan_reservations != nullptr
                && api.engine_model_navigate_reservations != nullptr
                && api.engine_model_navigate_formation != nullptr
                && api.engine_model_reconsider_reservations != nullptr
                && api.engine_driven_step != nullptr && api.engine_driven_schedule != nullptr
                && api.driven_step_with_receipt != nullptr
                && api.driven_reserved_step_with_receipt != nullptr
                && api.engine_driven_step_with_receipt != nullptr,
            "eleven legacy and three appended driven dispatch entries");
    const auto prefix = offsetof(RgnNativeApi, driven_step_with_receipt);
    std::memset(reinterpret_cast<unsigned char*>(&api) + prefix, 0xA5, sizeof(api) - prefix);
    const auto original = bytes(api);
    api.struct_size = static_cast<uint32_t>(prefix);
    require(rgn_native_get_api(RGN_NATIVE_ABI_VERSION_MAJOR, &api) == RGN_NAVIGATION_SUCCESS,
            "legacy dispatch prefix");
    const auto actual = bytes(api);
    for (std::size_t i = prefix; i < sizeof(api); ++i)
        require(actual[i] == original[i], "legacy dispatch copy cannot overwrite appended storage");
    std::cout << "C_receipt_dispatch legacy=11 added=3 prefix=1\n";
}
void storageBoundaries() {
    RgnDrivenMovement movement{};
    movement.struct_size = sizeof(movement);
    movement.struct_version = 1;
    RgnReservedDrivenMovement reserved{};
    reserved.struct_size = sizeof(reserved);
    reserved.struct_version = 1;
    RgnNavigationEngineFrame frame = RGN_NAVIGATION_ENGINE_FRAME_INIT;
    const auto initialMovement = bytes(movement);
    const auto initialReserved = bytes(reserved);
    const auto initialFrame = bytes(frame);
    auto receipt = seedReceipt();
    receipt.struct_version = 99;
    const auto initialReceipt = bytes(receipt);
    require(rgn_driven_step_with_receipt(nullptr, 0, &movement, &receipt)
                    == RGN_NAVIGATION_INVALID_ARGUMENT
                && rgn_driven_reserved_step_with_receipt(
                       nullptr, nullptr, nullptr, 0, &reserved, &receipt)
                       == RGN_NAVIGATION_INVALID_ARGUMENT
                && rgn_navigation_engine_driven_step_with_receipt(
                       nullptr, nullptr, nullptr, 0, &frame, &movement, &receipt)
                       == RGN_NAVIGATION_INVALID_ARGUMENT
                && bytes(receipt) == initialReceipt,
            "all entry points reject receipt storage before input access");
    receipt = seedReceipt();
    require(rgn_driven_reserved_step_with_receipt(nullptr, nullptr, nullptr, 0, &reserved, &receipt)
                    == RGN_NAVIGATION_INVALID_ARGUMENT
                && !receipt.present && !receipt.has_constraint,
            "reserved API refusal clears a valid receipt");
    receipt = seedReceipt();
    require(rgn_navigation_engine_driven_step_with_receipt(
                nullptr, nullptr, nullptr, 0, &frame, &movement, &receipt)
                    == RGN_NAVIGATION_INVALID_ARGUMENT
                && !receipt.present && !receipt.has_constraint,
            "Engine API refusal clears a valid receipt");
    require(bytes(movement) == initialMovement && bytes(reserved) == initialReserved
                && bytes(frame) == initialFrame,
            "every primary output preserves its legacy API-error contract");
    std::cout << "C_receipt_storage operations=3 cleared=2 primary_preserved=3\n";
}
} // namespace
void drivenReceiptControllerContracts(std::shared_ptr<const TrajectoryConstraint> support,
                                      const RgnDrivenSettings& settings) {
    dispatchReceipt();
    storageBoundaries();
    for (bool flight : {false, true})
        for (bool reverse : {false, true})
            for (float offset : {0.F, 3.F}) {
                Fixture moving(support, settings, flight, reverse, offset);
                ordinaryReceipt(moving, RGN_DRIVEN_STEP_MODEL);
                Fixture parking(support, settings, flight, reverse, offset);
                parking.controller.value->braking(true);
                ordinaryReceipt(parking, RGN_DRIVEN_STEP_HOST_PARKING);
                Fixture holding(support, settings, flight, reverse, offset);
                reservationReceipt(holding);
                refusedReceipt(holding);
                Fixture extended(support, settings, flight, reverse, offset);
                extendedReceipt(extended);
                maskedEngineReceipt(extended);
                std::cout << "C_receipt_controller flight=" << flight << " reverse=" << reverse
                          << " offset=" << offset
                          << " model=1 parking=1 hold=1 invalid=12 extended=1 masked=1\n";
            }
    exceptionReceipt(std::move(support), settings);
}
} // namespace rgn::test
