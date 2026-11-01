#include <rgn/engine/plugins/plugin_motion_model.h>
#include <rgn/motion/models/motion_model_setup.h>
#include <rgn/motion/models/navigation_motion_driver.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test/motion_driver_proposal_contract.h>
#include <rgn/test/motion_driver_rollout_contract.h>
#include <rgn/test/motion_driver_search_contract.h>
#include <rgn/test/motion_driver_trace.h>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <thread>
#include <utility>

namespace {
using namespace rgn;
void check(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
bool equal(RgnVec3 a, RgnVec3 b) {
    return a.x == b.x && a.y == b.y && a.z == b.z;
}
bool equal(const RgnMotionStep& a, const RgnMotionStep& b) {
    const auto& x = a.state;
    const auto& y = b.state;
    return a.struct_size == b.struct_size && a.struct_version == b.struct_version
           && x.struct_size == y.struct_size && x.struct_version == y.struct_version
           && equal(x.transform.translation, y.transform.translation)
           && equal(x.transform.forward, y.transform.forward)
           && equal(x.transform.up, y.transform.up) && equal(x.linear_velocity, y.linear_velocity)
           && equal(x.angular_velocity, y.angular_velocity)
           && x.engine_speed_radians == y.engine_speed_radians && x.gear == y.gear
           && equal(a.linear_acceleration, b.linear_acceleration)
           && equal(a.angular_acceleration, b.angular_acceleration)
           && a.traction_usage == b.traction_usage && a.rollover_risk == b.rollover_risk
           && a.stalled == b.stalled;
}
struct Host {
    std::atomic<int> retained, released, calls;
    int failure{};
};
void RGN_NATIVE_CALL retain(void* value) {
    ++static_cast<Host*>(value)->retained;
}
void RGN_NATIVE_CALL release(void* value) {
    ++static_cast<Host*>(value)->released;
}
int32_t RGN_NATIVE_CALL step(void* value,
                             const RgnMotionState* state,
                             const RgnMotionControl*,
                             const RgnMotionEnvironment*,
                             float seconds,
                             RgnMotionStep* output) {
    auto& host = *static_cast<Host*>(value);
    ++host.calls;
    output->state = *state;
    output->state.transform.translation.x += seconds * 2;
    if (host.failure == 1)
        return RGN_NAVIGATION_INTERNAL_ERROR;
    if (host.failure == 2)
        output->state.linear_velocity.x = std::numeric_limits<float>::quiet_NaN();
    if (host.failure == 3)
        output->state.struct_version = 99;
    if (host.failure == 4)
        output->stalled = 2;
    if (host.failure == 5)
        throw std::runtime_error("host failure");
    return RGN_NAVIGATION_SUCCESS;
}
void vehicleContactForces() {
    GroundVehicleMotionModel native;
    RgnMotionModel* encodedModel{};
    check(rgn_motion_model_ground_vehicle(nullptr, &encodedModel) == RGN_NAVIGATION_SUCCESS,
          "contact model");
    NavigationMotionEnvironment environment;
    const auto advance = [&](NavigationMotionState state,
                             NavigationMotionControl control,
                             float dt) {
        const auto expected = native.step(state, control, environment, dt);
        const auto s = plugin_detail::convert(state);
        const auto c = plugin_detail::convert(control);
        const auto e = plugin_detail::convert(environment);
        auto actual = plugin_detail::convert(NavigationMotionStep{});
        check(rgn_motion_model_step(encodedModel, &s, &c, &e, dt, &actual) == RGN_NAVIGATION_SUCCESS
                  && equal(actual, plugin_detail::convert(expected)),
              "contact forces C/native parity");
        const auto bound = environment.gravity.length() * environment.surfaceFriction;
        check(expected.linearAcceleration.length() <= bound + 1.e-5F,
              "combined tire force respects friction circle");
        return expected;
    };
    NavigationMotionControl brake;
    brake.brake = 1;
    for (float speed : {0.F, .005F, -.005F}) {
        NavigationMotionState state;
        state.linearVelocity = {speed, 0, 0};
        const auto stopped = advance(state, brake, .5F);
        check(stopped.state.linearVelocity.length() < 1.e-7F,
              "passive brake stops without creating reverse propulsion");
    }
    NavigationMotionState sliding;
    sliding.linearVelocity = {0, 1, 0};
    const auto grip = advance(sliding, {}, 1.F / 60.F);
    check(grip.state.linearVelocity.y < sliding.linearVelocity.y
              && grip.state.linearVelocity.y >= 0,
          "tire force dissipates lateral slip");
    NavigationMotionControl accelerating;
    accelerating.throttle = 1;
    check(advance(sliding, accelerating, 1.F / 60.F).state.linearVelocity.y < 1,
          "lateral force uses remaining longitudinal traction");
    environment.surfaceFriction = 0;
    const auto ice = advance(sliding, brake, 1.F / 60.F);
    check(ice.state.linearVelocity == sliding.linearVelocity && ice.linearAcceleration == Vec3{},
          "no adhesion cannot erase lateral momentum");
    GroundVehicleMotionSettings passiveSettings;
    passiveSettings.aerodynamicDrag = 0;
    passiveSettings.rollingResistance = 0;
    GroundVehicleMotionModel passive(passiveSettings);
    NavigationMotionState turning;
    turning.linearVelocity = {3, 0, 0};
    NavigationMotionControl steering;
    steering.steering = 1;
    environment = {};
    for (int tick = 0; tick < 120; ++tick) {
        const auto next = passive.step(turning, steering, environment, .01F);
        check(next.state.linearVelocity.lengthSquared()
                  <= turning.linearVelocity.lengthSquared() + 1.e-5F,
              "unpowered steering does not inject kinetic energy");
        turning = next.state;
    }
    rgn_motion_model_destroy(encodedModel);
}
void driverParity() {
    GroundVehicleMotionModel native;
    RgnMotionModel* model{};
    check(rgn_motion_model_ground_vehicle(nullptr, &model) == RGN_NAVIGATION_SUCCESS,
          "driver model");
    NavigationMotionState state;
    NavigationMotionControl control;
    NavigationMotionEnvironment environment;
    RgnMotionDriverSettings config = RGN_MOTION_DRIVER_SETTINGS_INIT;
    const auto settings = MotionDriverSetup{}
                              .horizon(.1F)
                              .predictionSteps(2)
                              .sweeps(1)
                              .orientationWeight(.2)
                              .angularVelocityWeight(.04)
                              .settings();
    config.horizon = settings.horizon;
    config.prediction_steps = settings.predictionSteps;
    config.sweeps = settings.sweeps;
    config.orientation_weight = settings.orientationWeight;
    config.angular_velocity_weight = settings.angularVelocityWeight;
    for (const float speed : {3.F, .01F, 0.F}) {
        for (int tick = 0; tick < 20; ++tick) {
            const Vec3 desired{speed, 0, 0};
            const auto expected =
                driveMotionModel(native, settings, environment, state, control, desired, .02F);
            auto s = plugin_detail::convert(state);
            auto c = plugin_detail::convert(control);
            auto e = plugin_detail::convert(environment);
            RgnVec3 velocity{speed, 0, 0};
            RgnMotionDriverResult result = RGN_MOTION_DRIVER_RESULT_INIT;
            check(rgn_motion_model_drive(model, &config, &e, &s, &c, &velocity, .02F, &result)
                      == RGN_NAVIGATION_SUCCESS,
                  "C driver call");
            check(equal(result.motion, plugin_detail::convert(expected.motion))
                      && result.control.throttle == expected.control.throttle
                      && result.control.brake == expected.control.brake
                      && result.model_steps == expected.modelSteps,
                  "C++/C exact driver parity");
            check(expected.modelSteps
                      <= (std::size_t{2}
                          + std::size_t{7} * 9U * static_cast<std::size_t>(settings.sweeps))
                                 * (static_cast<std::size_t>(settings.predictionSteps) + 1U)
                             + 1U,
                  "driver model calls must remain bounded");
            check(equal(result.motion,
                        plugin_detail::convert(
                            native.step(state, expected.control, environment, .02F))),
                  "driver result must come from actual model integration");
            result.model_steps = 42;
            auto invalid = config;
            invalid.sweeps = 0;
            check(rgn_motion_model_drive(model, &invalid, &e, &s, &c, &velocity, .02F, &result)
                          == RGN_NAVIGATION_INVALID_ARGUMENT
                      && result.model_steps == 42,
                  "invalid driver must preserve output");
            state = expected.motion.state;
            control = expected.control;
        }
    }
    rgn_motion_model_destroy(model);
}
void ownershipAndFailures() {
    Host host;
    RgnMotionModelSettings settings{
        sizeof(settings), 1, "test.motion", 11, &host, &step, &retain, &release};
    RgnMotionModel* model{};
    check(rgn_motion_model_custom(&settings, &model) == RGN_NAVIGATION_SUCCESS, "create callback");
    check(host.retained == 1 && host.released == 0, "one initial retention");
    RgnMotionModelRegistry* registry{};
    check(rgn_motion_model_registry_create(&registry) == RGN_NAVIGATION_SUCCESS, "create registry");
    check(rgn_motion_model_registry_register(registry, 42, model) == RGN_NAVIGATION_SUCCESS,
          "register model");
    check(rgn_motion_model_registry_register(registry, 42, model)
              == RGN_NAVIGATION_INVALID_ARGUMENT,
          "reject duplicate");
    check(rgn_motion_model_registry_register(registry, 0, model) == RGN_NAVIGATION_INVALID_ARGUMENT,
          "reject zero id");
    check(rgn_motion_model_registry_register(registry, 1, model) == RGN_NAVIGATION_SUCCESS,
          "second id");
    uint64_t ids[]{99, 99};
    size_t count{};
    check(rgn_motion_model_registry_copy_ids(registry, ids, 1, &count)
                  == RGN_NAVIGATION_BUDGET_EXCEEDED
              && count == 2 && ids[0] == 99,
          "undersized buffer unchanged");
    check(rgn_motion_model_registry_copy_ids(registry, ids, 2, &count) == RGN_NAVIGATION_SUCCESS
              && ids[0] == 1 && ids[1] == 42,
          "sorted identifiers");
    RgnMotionModel* resolved{};
    check(rgn_motion_model_registry_resolve(registry, 42, &resolved) == RGN_NAVIGATION_SUCCESS,
          "resolve retained model");
    rgn_motion_model_destroy(model);
    check(rgn_motion_model_registry_unregister(registry, 42) == RGN_NAVIGATION_SUCCESS,
          "unregister");
    check(rgn_motion_model_registry_unregister(registry, 42) == RGN_NAVIGATION_NOT_READY,
          "missing registration");
    rgn_motion_model_registry_clear(registry);
    rgn_motion_model_registry_destroy(registry);
    check(host.released == 0, "resolved owner survives registry destruction");
    auto state = plugin_detail::convert(NavigationMotionState{});
    auto control = plugin_detail::convert(NavigationMotionControl{});
    auto environment = plugin_detail::convert(NavigationMotionEnvironment{});
    auto output = plugin_detail::convert(NavigationMotionStep{});
    check(rgn_motion_model_step(resolved, &state, &control, &environment, .5F, &output)
                  == RGN_NAVIGATION_SUCCESS
              && output.state.transform.translation.x == 1,
          "retained callback executes");
    for (int failure = 1; failure <= 5; ++failure) {
        host.failure = failure;
        output.state.transform.translation.x = 99;
        const auto previous = output;
        check(rgn_motion_model_step(resolved, &state, &control, &environment, .5F, &output)
                  == RGN_NAVIGATION_INTERNAL_ERROR,
              "invalid callback is an explicit failure");
        check(equal(previous, output), "failure preserves output");
        RgnMotionDriverResult driven = RGN_MOTION_DRIVER_RESULT_INIT;
        driven.model_steps = 42;
        RgnVec3 desired{};
        check(rgn_motion_model_drive(
                  resolved, nullptr, &environment, &state, &control, &desired, .1F, &driven)
                      == RGN_NAVIGATION_INTERNAL_ERROR
                  && driven.model_steps == 42,
              "driver failure preserves output, including callback failures");
    }
    host.failure = 0;
    const int calls = host.calls;
    check(rgn_motion_model_step(resolved, &state, &control, &environment, 0, &output)
                  == RGN_NAVIGATION_INVALID_ARGUMENT
              && host.calls == calls,
          "invalid request does not invoke host");
    std::atomic<bool> passed{true};
    auto replay = [&] {
        for (int i = 0; i < 1000; ++i) {
            auto result = plugin_detail::convert(NavigationMotionStep{});
            if (rgn_motion_model_step(resolved, &state, &control, &environment, .01F, &result)
                != RGN_NAVIGATION_SUCCESS)
                passed = false;
        }
    };
    std::thread first(replay), second(replay);
    first.join();
    second.join();
    check(passed, "concurrent retained queries");
    rgn_motion_model_destroy(resolved);
    check(host.released == 1, "release exactly once");
    settings.release = nullptr;
    check(rgn_motion_model_custom(&settings, &model) == RGN_NAVIGATION_INVALID_ARGUMENT
              && model == nullptr && host.retained == 1,
          "reject mismatched lifetime hooks");
}
void builtinParity(std::ostream& csv) {
    const auto vehicle =
        makeGroundVehicleMotionModel([](auto& c) { c.mass(1400).wheelBase(2.7F); });
    const auto flight = makeSixDofMotionModel([](auto& c) { c.mass(1000).gravityScale(1); });
    check(vehicle && flight, "native builders");
    check(!makeSixDofMotionModel([](auto& c) { c.mass(-1); }), "invalid native builder");
    const float infinity = std::numeric_limits<float>::infinity();
    for (auto field : {&GroundVehicleMotionSettings::mass,
                       &GroundVehicleMotionSettings::wheelBase,
                       &GroundVehicleMotionSettings::trackWidth,
                       &GroundVehicleMotionSettings::centerOfMassHeight,
                       &GroundVehicleMotionSettings::wheelRadius,
                       &GroundVehicleMotionSettings::maximumEngineForce,
                       &GroundVehicleMotionSettings::maximumBrakeForce,
                       &GroundVehicleMotionSettings::aerodynamicDrag,
                       &GroundVehicleMotionSettings::rollingResistance,
                       &GroundVehicleMotionSettings::maximumSteeringRadians,
                       &GroundVehicleMotionSettings::finalDriveRatio,
                       &GroundVehicleMotionSettings::idleEngineSpeed,
                       &GroundVehicleMotionSettings::redlineEngineSpeed}) {
        GroundVehicleMotionSettings invalid;
        invalid.*field = infinity;
        check(!invalid.valid(), "infinite vehicle setting accepted");
    }
    for (auto field : {&SixDofMotionSettings::mass,
                       &SixDofMotionSettings::maximumThrust,
                       &SixDofMotionSettings::maximumLift,
                       &SixDofMotionSettings::wingArea,
                       &SixDofMotionSettings::liftCoefficient,
                       &SixDofMotionSettings::dragCoefficient,
                       &SixDofMotionSettings::stallSpeed,
                       &SixDofMotionSettings::gravityScale}) {
        SixDofMotionSettings invalid;
        invalid.*field = infinity;
        check(!invalid.valid(), "infinite six-dof setting accepted");
    }
    for (int kind = 0; kind < 2; ++kind) {
        const INavigationMotionModel& native =
            kind == 0 ? static_cast<const INavigationMotionModel&>(*vehicle)
                      : static_cast<const INavigationMotionModel&>(*flight);
        RgnMotionModel* model{};
        check((kind == 0 ? rgn_motion_model_ground_vehicle(nullptr, &model)
                         : rgn_motion_model_six_dof(nullptr, &model))
                  == RGN_NAVIGATION_SUCCESS,
              "create built-in");
        NavigationMotionState state;
        NavigationMotionEnvironment environment;
        const NavigationMotionControl control{.6F, 0, .05F, .01F, .02F, 0, .2F};
        bool refused = false;
        try {
            static_cast<void>(native.step(state, control, environment, 0));
        } catch (const std::invalid_argument&) {
            refused = true;
        }
        check(refused, "native invalid step silently returned an empty state");
        const auto c = plugin_detail::convert(control);
        const auto e = plugin_detail::convert(environment);
        for (int i = 0; i < 1000; ++i) {
            const auto input = plugin_detail::convert(state);
            const auto expected = native.step(state, control, environment, .002F);
            const auto encoded = plugin_detail::convert(expected);
            auto actual = plugin_detail::convert(NavigationMotionStep{});
            check(rgn_motion_model_step(model, &input, &c, &e, .002F, &actual)
                      == RGN_NAVIGATION_SUCCESS,
                  "builtin step");
            check(equal(encoded, actual), "C and native dynamics must agree exactly");
            state = expected.state;
            if (i % 10 == 0)
                csv << (kind == 0 ? "vehicle" : "six-dof") << ','
                    << static_cast<float>(i + 1) * .002F << ',' << state.transform.translation.x
                    << ',' << state.transform.translation.y << ',' << state.transform.translation.z
                    << ',' << state.linearVelocity.length() << '\n';
        }
        rgn_motion_model_destroy(model);
    }
}
void settingsOwnership() {
    GroundVehicleMotionSettings settings;
    GroundVehicleMotionModel original(settings);
    settings.mass = 0;
    GroundVehicleMotionModel invalid(settings);
    check(original.valid() && !invalid.valid(), "model owns validated settings");
    auto copied = original;
    auto moved = std::move(copied);
    // Moving transfers the validated settings and explicitly invalidates the source.
    // NOLINTNEXTLINE(bugprone-use-after-move,clang-analyzer-cplusplus.Move)
    check(moved.valid() && !copied.valid(), "moved vehicle preserves validity contract");
    moved = invalid;
    check(!moved.valid(), "copy assignment updates invalid settings");
    moved = original;
    check(moved.valid(), "copy assignment updates valid settings");
    copied = std::move(moved);
    // NOLINTNEXTLINE(bugprone-use-after-move,clang-analyzer-cplusplus.Move)
    check(copied.valid() && !moved.valid(), "move assignment preserves validity contract");
    SixDofMotionSettings spatial;
    SixDofMotionModel flight(spatial);
    spatial.mass = 0;
    auto invalidFlight = SixDofMotionModel(spatial);
    flight = invalidFlight;
    check(!flight.valid() && !invalidFlight.valid(), "six-dof copy assignment updates validation");
    flight = SixDofMotionModel{};
    check(flight.valid(), "six-dof assignment restores validation");
}
} // namespace
int main(int argc, char** argv) {
    try {
        check(argc == 2, "CSV output path");
        std::ofstream csv(argv[1]);
        check(csv.good(), "open CSV");
        csv << "model,seconds,x,y,z,speed\n";
        ownershipAndFailures();
        vehicleContactForces();
        driverParity();
        test::motionDriverTraceContracts();
        test::rollout_contract::run();
        test::driver_proposal_contract::run();
        test::control_search_contract::run();
        builtinParity(csv);
        settingsOwnership();
        std::cout << "Motion model ABI, ownership, failures and native parity passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
