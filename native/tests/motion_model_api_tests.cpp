#include <beyond_the_stars/engine/plugins/plugin_motion_model.h>
#include <beyond_the_stars/motion/models/motion_model_setup.h>
#include <beyond_the_stars/motion/models/navigation_motion_driver.h>
#include <beyond_the_stars/motion/models/navigation_motion_model.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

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
using namespace beyond_the_stars;
void check(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
bool equal(BtsVec3 a, BtsVec3 b) {
    return a.x == b.x && a.y == b.y && a.z == b.z;
}
bool equal(const BtsMotionStep& a, const BtsMotionStep& b) {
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
void BTS_NATIVE_CALL retain(void* value) {
    ++static_cast<Host*>(value)->retained;
}
void BTS_NATIVE_CALL release(void* value) {
    ++static_cast<Host*>(value)->released;
}
int32_t BTS_NATIVE_CALL step(void* value,
                             const BtsMotionState* state,
                             const BtsMotionControl*,
                             const BtsMotionEnvironment*,
                             float seconds,
                             BtsMotionStep* output) {
    auto& host = *static_cast<Host*>(value);
    ++host.calls;
    output->state = *state;
    output->state.transform.translation.x += seconds * 2;
    if (host.failure == 1)
        return BTS_NAVIGATION_INTERNAL_ERROR;
    if (host.failure == 2)
        output->state.linear_velocity.x = std::numeric_limits<float>::quiet_NaN();
    if (host.failure == 3)
        output->state.struct_version = 99;
    if (host.failure == 4)
        output->stalled = 2;
    if (host.failure == 5)
        throw std::runtime_error("host failure");
    return BTS_NAVIGATION_SUCCESS;
}
void driverParity() {
    GroundVehicleMotionModel native;
    BtsMotionModel* model{};
    check(bts_motion_model_ground_vehicle(nullptr, &model) == BTS_NAVIGATION_SUCCESS,
          "driver model");
    NavigationMotionState state;
    NavigationMotionControl control;
    NavigationMotionEnvironment environment;
    BtsMotionDriverSettings config = BTS_MOTION_DRIVER_SETTINGS_INIT;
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
            BtsVec3 velocity{speed, 0, 0};
            BtsMotionDriverResult result = BTS_MOTION_DRIVER_RESULT_INIT;
            check(bts_motion_model_drive(model, &config, &e, &s, &c, &velocity, .02F, &result)
                      == BTS_NAVIGATION_SUCCESS,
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
            check(bts_motion_model_drive(model, &invalid, &e, &s, &c, &velocity, .02F, &result)
                          == BTS_NAVIGATION_INVALID_ARGUMENT
                      && result.model_steps == 42,
                  "invalid driver must preserve output");
            state = expected.motion.state;
            control = expected.control;
        }
    }
    bts_motion_model_destroy(model);
}
void ownershipAndFailures() {
    Host host;
    BtsMotionModelSettings settings{
        sizeof(settings), 1, "test.motion", 11, &host, &step, &retain, &release};
    BtsMotionModel* model{};
    check(bts_motion_model_custom(&settings, &model) == BTS_NAVIGATION_SUCCESS, "create callback");
    check(host.retained == 1 && host.released == 0, "one initial retention");
    BtsMotionModelRegistry* registry{};
    check(bts_motion_model_registry_create(&registry) == BTS_NAVIGATION_SUCCESS, "create registry");
    check(bts_motion_model_registry_register(registry, 42, model) == BTS_NAVIGATION_SUCCESS,
          "register model");
    check(bts_motion_model_registry_register(registry, 42, model)
              == BTS_NAVIGATION_INVALID_ARGUMENT,
          "reject duplicate");
    check(bts_motion_model_registry_register(registry, 0, model) == BTS_NAVIGATION_INVALID_ARGUMENT,
          "reject zero id");
    check(bts_motion_model_registry_register(registry, 1, model) == BTS_NAVIGATION_SUCCESS,
          "second id");
    uint64_t ids[]{99, 99};
    size_t count{};
    check(bts_motion_model_registry_copy_ids(registry, ids, 1, &count)
                  == BTS_NAVIGATION_BUDGET_EXCEEDED
              && count == 2 && ids[0] == 99,
          "undersized buffer unchanged");
    check(bts_motion_model_registry_copy_ids(registry, ids, 2, &count) == BTS_NAVIGATION_SUCCESS
              && ids[0] == 1 && ids[1] == 42,
          "sorted identifiers");
    BtsMotionModel* resolved{};
    check(bts_motion_model_registry_resolve(registry, 42, &resolved) == BTS_NAVIGATION_SUCCESS,
          "resolve retained model");
    bts_motion_model_destroy(model);
    check(bts_motion_model_registry_unregister(registry, 42) == BTS_NAVIGATION_SUCCESS,
          "unregister");
    check(bts_motion_model_registry_unregister(registry, 42) == BTS_NAVIGATION_NOT_READY,
          "missing registration");
    bts_motion_model_registry_clear(registry);
    bts_motion_model_registry_destroy(registry);
    check(host.released == 0, "resolved owner survives registry destruction");
    auto state = plugin_detail::convert(NavigationMotionState{});
    auto control = plugin_detail::convert(NavigationMotionControl{});
    auto environment = plugin_detail::convert(NavigationMotionEnvironment{});
    auto output = plugin_detail::convert(NavigationMotionStep{});
    check(bts_motion_model_step(resolved, &state, &control, &environment, .5F, &output)
                  == BTS_NAVIGATION_SUCCESS
              && output.state.transform.translation.x == 1,
          "retained callback executes");
    for (int failure = 1; failure <= 5; ++failure) {
        host.failure = failure;
        output.state.transform.translation.x = 99;
        const auto previous = output;
        check(bts_motion_model_step(resolved, &state, &control, &environment, .5F, &output)
                  == BTS_NAVIGATION_INTERNAL_ERROR,
              "invalid callback is an explicit failure");
        check(equal(previous, output), "failure preserves output");
        BtsMotionDriverResult driven = BTS_MOTION_DRIVER_RESULT_INIT;
        driven.model_steps = 42;
        BtsVec3 desired{};
        check(bts_motion_model_drive(
                  resolved, nullptr, &environment, &state, &control, &desired, .1F, &driven)
                      == BTS_NAVIGATION_INTERNAL_ERROR
                  && driven.model_steps == 42,
              "driver failure preserves output, including callback failures");
    }
    host.failure = 0;
    const int calls = host.calls;
    check(bts_motion_model_step(resolved, &state, &control, &environment, 0, &output)
                  == BTS_NAVIGATION_INVALID_ARGUMENT
              && host.calls == calls,
          "invalid request does not invoke host");
    std::atomic<bool> passed{true};
    auto replay = [&] {
        for (int i = 0; i < 1000; ++i) {
            auto result = plugin_detail::convert(NavigationMotionStep{});
            if (bts_motion_model_step(resolved, &state, &control, &environment, .01F, &result)
                != BTS_NAVIGATION_SUCCESS)
                passed = false;
        }
    };
    std::thread first(replay), second(replay);
    first.join();
    second.join();
    check(passed, "concurrent retained queries");
    bts_motion_model_destroy(resolved);
    check(host.released == 1, "release exactly once");
    settings.release = nullptr;
    check(bts_motion_model_custom(&settings, &model) == BTS_NAVIGATION_INVALID_ARGUMENT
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
        BtsMotionModel* model{};
        check((kind == 0 ? bts_motion_model_ground_vehicle(nullptr, &model)
                         : bts_motion_model_six_dof(nullptr, &model))
                  == BTS_NAVIGATION_SUCCESS,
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
            check(bts_motion_model_step(model, &input, &c, &e, .002F, &actual)
                      == BTS_NAVIGATION_SUCCESS,
                  "builtin step");
            check(equal(encoded, actual), "C and native dynamics must agree exactly");
            state = expected.state;
            if (i % 10 == 0)
                csv << (kind == 0 ? "vehicle" : "six-dof") << ','
                    << static_cast<float>(i + 1) * .002F << ',' << state.transform.translation.x
                    << ',' << state.transform.translation.y << ',' << state.transform.translation.z
                    << ',' << state.linearVelocity.length() << '\n';
        }
        bts_motion_model_destroy(model);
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
        driverParity();
        builtinParity(csv);
        settingsOwnership();
        std::cout << "Motion model ABI, ownership, failures and native parity passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
