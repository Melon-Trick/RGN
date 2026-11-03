#include <rgn/engine/navigation_engine.h>
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/controller_step_transaction.h>
#include <rgn/motion/control/driven_motion_setup.h>
#include <rgn/motion/control/preparation/driven_step.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/models/motion_driver_rollout.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/test/counted_motion_model.h>
#include <rgn/test/driven_preparation_contract.h>
#include <rgn/test/driven_preview_contract.h>
#include <rgn/test/driven_response_contract.h>
#include <rgn/test/driven_support_contract.h>
#include <rgn/test/motion_plan_fixture.h>
#include <rgn/world/geometry/triangle_soup.h>

#include <array>
#include <cmath>
#include <cstddef>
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
constexpr float dt = 1.F / 60.F;
MovementController route(NavigationEngine& engine, Vec3 start, Vec3 end) {
    const auto agent = engine.agent([](auto& a) { a.flight().radius(.25F).height(.5F).speed(2); });
    require(agent.has_value(), "agent");
    require(engine.navigate(*agent, start, end).pathStatus == PathStatus::success, "route");
    NavigationAgentProfile profile;
    profile.radius = .25F;
    profile.height = .5F;
    profile.maximumSpeed = 2;
    static_cast<void>(profile.domains.allow(navigation_domains::volume));
    MovementController controller(profile);
    require(controller.setMotionPlan(*engine.motionPlan(*agent)->segment(0)), "retained plan");
    return controller;
}
class EscapingModel final : public INavigationMotionModel {
public:
    bool throws{};
    std::string_view name() const noexcept override {
        return "escaping-test-model";
    }
    bool valid() const noexcept override {
        return true;
    }
    NavigationMotionStep step(const NavigationMotionState& state,
                              const NavigationMotionControl&,
                              const NavigationMotionEnvironment&,
                              float) const override {
        if (throws)
            throw std::runtime_error("host model failed");
        NavigationMotionStep out;
        out.state = state;
        out.state.transform.translation = {1000, 0, 0};
        return out;
    }
};
class UncontrollableAccelerationModel final : public INavigationMotionModel {
public:
    std::string_view name() const noexcept override {
        return "uncontrollable-acceleration-test-model";
    }
    bool valid() const noexcept override {
        return true;
    }
    NavigationMotionStep step(const NavigationMotionState& state,
                              const NavigationMotionControl&,
                              const NavigationMotionEnvironment&,
                              float deltaTime) const override {
        NavigationMotionStep result;
        result.state = state;
        result.state.linearVelocity.x += deltaTime * 100;
        result.state.transform.translation += result.state.linearVelocity * deltaTime;
        return result;
    }
};
void bounded(const NavigationAgentProfile& profile,
             const NavigationDrivenState& before,
             const NavigationDrivenState& after) {
    const auto velocity = after.motion.state.linearVelocity;
    const auto acceleration = (velocity - before.motion.state.linearVelocity) / dt;
    const auto jerk = (acceleration - before.observedAcceleration) / dt;
    const auto magnitude = [](Vec3 v) { return std::hypot(double(v.x), double(v.y), double(v.z)); };
    const auto accelerationLimit =
        dot(velocity - before.motion.state.linearVelocity, before.motion.state.linearVelocity) < 0
            ? profile.maximumDeceleration
            : profile.maximumAcceleration;
    require(magnitude(velocity) <= double(profile.maximumSpeed), "actual model speed bound");
    require(magnitude(acceleration) <= double(accelerationLimit),
            "actual model acceleration bound");
    require(magnitude(jerk) <= double(profile.maximumJerk), "actual model jerk bound");
}
void unchanged(const MovementController& a, const MovementController& b) {
    const auto x = a.progress(), y = b.progress();
    require(x.status == y.status && x.pathPointIndex == y.pathPointIndex
                && x.secondsWithoutProgress == y.secondsWithoutProgress
                && x.referenceRemainingDistance == y.referenceRemainingDistance,
            "refused model step must preserve controller progress");
}
void composedStepContracts(NavigationEngine& engine) {
    std::size_t accepted{}, rollbacks{};
    for (float y : {-3.F, 0.F, 3.F})
        for (bool reverse : {false, true}) {
            const Vec3 start{reverse ? 4.F : -4.F, y, 0};
            const auto routeOwner = route(engine, start, {-start.x, y, 0});
            MovementControllerSettings tracking;
            tracking.maximumPredictionSteps =
                0; // Caller explicitly chooses this single-step suite.
            MovementController legacy(routeOwner.agent(), tracking),
                composed(routeOwner.agent(), tracking);
            require(legacy.setMotionPlan(test::requiredMotionPlan(routeOwner))
                        && composed.setMotionPlan(test::requiredMotionPlan(routeOwner)),
                    "shared retained route");
            NavigationDrivenState state;
            state.motion.state.transform.translation = start;
            state.motion.state.transform.forward = {reverse ? -1.F : 1.F, 0, 0};
            NavigationDrivenSettings settings;
            settings.parkingEnabled = false;
            settings.driver.predictionSteps = 1;
            settings.driver.horizon = dt;
            GroundVehicleMotionModel model;
            const motion_detail::StatelessMotionDriverRollout rollout{model};
            std::optional<NavigationDrivenStepOrigin> expectedOrigin, origin;
            const auto expected = driveMovement(legacy, model, settings, state, dt, expectedOrigin);
            const auto before = snapshotMotionController(composed);
            require(before.has_value(), "tracking checkpoint before outer admission");
            {
                motion_detail::ControllerStepTransaction admission(composed);
                origin = NavigationDrivenStepOrigin::hostParking; // Must not leak into a refused
                                                                  // attempt.
                const auto candidate = motion_detail::driveMovementStep(
                    composed, rollout, settings, state, dt, false, &origin);
                require(
                    candidate.movement.valid && candidate.status == expected.status
                        && candidate.modelSteps == expected.modelSteps && origin == expectedOrigin
                        && candidate.next.motion.state.transform
                               == expected.next.motion.state.transform
                        && candidate.next.motion.state.linearVelocity
                               == expected.next.motion.state.linearVelocity
                        && candidate.movement.target == expected.movement.target
                        && candidate.movement.pathPointIndex == expected.movement.pathPointIndex,
                    "private backend step preserves public stateless selection and route facts");
                ++accepted;
                // Explicit simulated host refusal: no commit; controller authority stays prior.
            }
            unchanged(composed, *before);
            ++rollbacks;
            const auto candidate = motion_detail::driveMovementStep(
                composed, rollout, settings, state, dt, false, &origin);
            require(candidate.movement.valid,
                    "subsequent explicitly authorized attempt remains possible");
            unchanged(composed, legacy);
        }
    std::cout << "composed_step accepted=" << accepted << " outer_rollbacks=" << rollbacks << '\n';
}
void replay(NavigationEngine& engine, bool flight, bool reverse) {
    const Vec3 start = flight ? Vec3{0, 0, reverse ? 4.F : -4.F} : Vec3{reverse ? 4.F : -4.F, 0, 0};
    auto controller = route(engine, start, start * -1);
    auto untouched = snapshotMotionController(controller);
    NavigationDrivenState state;
    state.motion.state.transform.translation = start;
    if (reverse && !flight)
        state.motion.state.transform.forward = {-1, 0, 0};
    auto dynamics = drivenSettings(
        [](auto& c) { c.parking().driver([](auto& d) { d.horizon(.25F).sweeps(2); }); });
    if (flight) {
        dynamics.environment.gravity = {};
        dynamics.environment.fluidDensity = 0;
    }
    GroundVehicleMotionModel vehicle;
    SixDofMotionSettings air;
    air.maximumControlTorque = {};
    air.stallSpeed = 0;
    SixDofMotionModel aircraft(air);
    const INavigationMotionModel& model = flight
                                              ? static_cast<const INavigationMotionModel&>(aircraft)
                                              : static_cast<const INavigationMotionModel&>(vehicle);
    const auto config = NavigationMotionScheduleSettings{}.step(dt).steps(4096).hold(2);
    const auto prediction = buildDrivenSchedule(controller, model, dynamics, state, config);
    auto withoutHold = config;
    withoutHold.hold(0);
    const auto composable = buildDrivenSchedule(controller, model, dynamics, state, withoutHold);
    require(composable.schedule.status == PathStatus::success
                && composable.schedule.steps == prediction.schedule.steps
                && composable.schedule.points.size() + 1 == prediction.schedule.points.size()
                && composable.schedule.terminal.position == prediction.schedule.terminal.position,
            "model schedule without dwell preserves physical integration");
    std::cout << "flight=" << flight << " reverse=" << reverse
              << " status=" << static_cast<int>(prediction.schedule.status)
              << " steps=" << prediction.schedule.steps << " model_calls=" << prediction.modelSteps
              << '\n';
    if (prediction.schedule.status != PathStatus::success) {
        auto debug = snapshotMotionController(controller);
        auto pose = state;
        for (int i = 0; i < 4096; ++i) {
            const auto out = driveMovement(*debug, model, dynamics, pose, dt);
            if (i % 256 == 0 || i == 4095)
                std::cout << i << " x=" << out.next.motion.state.transform.translation.x
                          << " z=" << out.next.motion.state.transform.translation.z
                          << " speed=" << out.next.motion.state.linearVelocity.length()
                          << " desired=" << out.movement.desiredSpeed
                          << " end=" << out.movement.reachedPathEnd
                          << " status=" << static_cast<int>(out.status) << '\n';
            pose = out.next;
        }
    }
    require(prediction.schedule.status == PathStatus::success, "physical preview must arrive");
    unchanged(controller, *untouched);
    const auto exhausted = buildDrivenSchedule(
        controller, model, dynamics, state, NavigationMotionScheduleSettings{}.step(dt).steps(1));
    require(exhausted.schedule.status == PathStatus::budgetExceeded
                && exhausted.schedule.points.empty(),
            "budget failure must not publish a partial model schedule");
    auto noParking = dynamics;
    noParking.parking(false);
    require(buildDrivenSchedule(controller, model, noParking, state, config).schedule.status
                == PathStatus::invalidRequest,
            "goal hold requires an explicit parking contract");
    auto table = std::make_shared<NavigationReservations>();
    require(table->advance(1, 0) == ReservationStatus::success, "clock");
    require(table->reserve(1, 1, .251F, prediction.schedule.points).status
                == ReservationStatus::success,
            "actual model schedule admission");
    const auto execution = NavigationReservationExecution{}.source(table).owner(1, 1).body(.25F);
    std::size_t calls{};
    for (std::size_t i = 0; i < prediction.schedule.steps; ++i) {
        require(table->advance(1, static_cast<double>(i) * static_cast<double>(dt))
                    == ReservationStatus::success,
                "step clock");
        const auto next =
            executeReservedDrivenMovement(controller, model, dynamics, state, execution, dt);
        require(next.reservation.status == ReservationStatus::success && !next.waiting,
                "model replay must fit its own reservation");
        require(next.driven.next.motion.state.transform.translation
                    == prediction.schedule.points[i + 1].position,
                "forecast and physical execution must match exactly");
        calls += next.driven.modelSteps;
        bounded(controller.agent(), state, next.driven.next);
        state = next.driven.next;
    }
    require(calls == prediction.modelSteps && state.motion.state.linearVelocity == Vec3{}
                && state.motion.state.angularVelocity == Vec3{},
            "exact actuator rollout and parked goal");
}
void parkingIsHostCapture(NavigationEngine& engine) {
    auto controller = route(engine, {-4, 0, 0}, {4, 0, 0});
    controller.braking(true);
    NavigationDrivenState state;
    state.motion.state.transform.translation = {-4, 0, 0};
    state.motion.state.angularVelocity = {0, 0, .0005F};
    SixDofMotionSettings body;
    body.maximumControlTorque = {};
    body.maximumThrust = 0;
    body.maximumLift = 0;
    body.gravityScale = 0;
    SixDofMotionModel model(body);
    NavigationDrivenSettings settings;
    settings.environment.gravity = {};
    settings.environment.fluidDensity = 0;
    std::optional<NavigationDrivenStepOrigin> origin{NavigationDrivenStepOrigin::actionPrediction};
    const auto rotating = driveMovement(controller, model, settings, state, dt, origin);
    require(rotating.status == NavigationDrivenStatus::advanced
                && origin == NavigationDrivenStepOrigin::model
                && rotating.next.motion.state.angularVelocity == state.motion.state.angularVelocity,
            "zero-torque model cannot remove angular momentum without host parking");
    settings.parking(true).parkingThresholds(.001F, .001F);
    const auto captured = driveMovement(controller, model, settings, state, dt, origin);
    require(captured.status == NavigationDrivenStatus::parked && captured.modelSteps == 0
                && origin == NavigationDrivenStepOrigin::hostParking
                && captured.next.motion.state.angularVelocity == Vec3{}
                && captured.next.motion.angularAcceleration
                       == -state.motion.state.angularVelocity / dt,
            "explicit host parking captures residual rotation and reports its angular impulse");
}
bool reservedWorkCase(NavigationEngine& engine, Vec3 start, int kind) {
    auto controller = route(engine, start, start + Vec3{8, 0, 0});
    const auto baseline = snapshotMotionController(controller);
    require(baseline.has_value(), "reserved work snapshot");
    NavigationDrivenState observed;
    observed.motion.state.transform.translation = start;
    NavigationDrivenSettings settings;
    auto table = std::make_shared<NavigationReservations>();
    require(table->advance(1, 0) == ReservationStatus::success, "work clock");
    const std::array hold{NavigationTimedPoint{start, 0}, NavigationTimedPoint{start, 2}};
    require(table->reserve(1, 1, .251F, hold).status == ReservationStatus::success, "work owner");
    auto execution =
        NavigationReservationExecution{}.source(table).owner(kind == 2 ? 2 : 1, 1).body(.25F);
    UncontrollableAccelerationModel impossible;
    EscapingModel escaping;
    GroundVehicleMotionModel vehicle;
    const auto& delegate = kind == 0   ? static_cast<const INavigationMotionModel&>(impossible)
                           : kind == 1 ? static_cast<const INavigationMotionModel&>(escaping)
                                       : static_cast<const INavigationMotionModel&>(vehicle);
    test::CountedMotionModel model(delegate);
    if (kind == 3)
        execution.radius = 0;
    if (kind == 4)
        settings.parking(true);
    std::optional<NavigationDrivenStepOrigin> origin{NavigationDrivenStepOrigin::hostParking};
    const auto result =
        executeReservedDrivenMovement(controller, model, settings, observed, execution, dt, origin);
    if (kind < 4)
        require(!origin, "reserved refusal clears an earlier origin receipt");
    else
        require(origin
                    == (kind == 4 ? NavigationDrivenStepOrigin::reservedHold
                                  : NavigationDrivenStepOrigin::model),
                "reserved origin is admitted independently from work and completion");
    const bool accepted = kind >= 4;
    require(result.driven.movement.valid == accepted, "refused work never authorizes a proposal");
    if (kind == 0)
        require(result.driven.status == NavigationDrivenStatus::commandRejected,
                "inadmissible body refused");
    if (kind == 1)
        require(result.driven.status == NavigationDrivenStatus::supportRejected,
                "unsupported chord refused");
    if (kind == 2)
        require(result.reservation.status == ReservationStatus::stale, "stale reservation refused");
    if (kind < 3 || kind == 5)
        require(model.calls() > 0, "this path actually spent model work");
    else
        require(model.calls() == 0, "preflight and held waits perform no model work");
    if (!accepted || result.waiting)
        unchanged(controller, *baseline);
    require(table->sample(1, 1, 0).position == start && table->info().seconds == 0,
            "work receipt cannot publish occupancy or advance its clock");
    const bool complete = result.driven.modelSteps == model.calls();
    std::cout << "reserved_work kind=" << kind << " origin_y=" << start.y
              << " actual=" << model.calls() << " reported=" << result.driven.modelSteps
              << " preserved=" << complete << '\n';
    return complete;
}
void reservedWorkContracts(NavigationEngine& engine) {
    std::size_t missing{};
    for (float y : {0.F, 3.F})
        for (int kind = 0; kind != 6; ++kind)
            if (!reservedWorkCase(engine, {-4, y, 0}, kind))
                ++missing;
    require(missing == 0, "reserved refusals lost measured model work");
}
void rejectionAndWait(NavigationEngine& engine) {
    const Vec3 start{-4, 0, 0};
    auto controller = route(engine, start, {4, 0, 0});
    auto baseline = snapshotMotionController(controller);
    NavigationDrivenState state;
    state.motion.state.transform.translation = start;
    const auto dynamics = drivenSettings(
        [](auto& c) { c.parking().driver([](auto& d) { d.horizon(.25F).sweeps(2); }); });
    UncontrollableAccelerationModel uncontrollable;
    const auto impossible = driveMovement(controller, uncontrollable, dynamics, state, dt);
    require(impossible.status == NavigationDrivenStatus::commandRejected
                && impossible.modelSteps > 0,
            "unsupported actuator step preserves physical limits and reports attempted model work");
    unchanged(controller, *baseline);
    EscapingModel escaping;
    require(driveMovement(controller, escaping, dynamics, state, dt).status
                == NavigationDrivenStatus::supportRejected,
            "actual displaced pose must obey terrain");
    unchanged(controller, *baseline);
    escaping.throws = true;
    MovementControllerSettings ordinaryOnly;
    ordinaryOnly.prediction(MovementPredictionMode::brakingPrefix);
    MovementController unsupported(controller.agent(), ordinaryOnly);
    require(unsupported.setMotionPlan(test::requiredMotionPlan(controller)), "ordinary-only plan");
    auto unsupportedBaseline = snapshotMotionController(unsupported);
    require(unsupportedBaseline.has_value(), "ordinary-only snapshot");
    const auto unsupportedResult = driveMovement(unsupported, escaping, dynamics, state, dt);
    require(unsupportedResult.status == NavigationDrivenStatus::unsupportedPlan
                && unsupportedResult.modelSteps == 0 && !unsupportedResult.movement.valid,
            "unsupported prediction refuses before any throwing model callback");
    unchanged(unsupported, *unsupportedBaseline);
    const motion_detail::StatelessMotionDriverRollout unsupportedBackend{escaping};
    std::optional<NavigationDrivenStepOrigin> unsupportedOrigin = NavigationDrivenStepOrigin::model;
    const auto directUnsupported = motion_detail::driveMovementStep(
        unsupported, unsupportedBackend, dynamics, state, dt, false, &unsupportedOrigin);
    require(directUnsupported.status == NavigationDrivenStatus::unsupportedPlan
                && directUnsupported.modelSteps == 0 && !unsupportedOrigin,
            "private transaction port rejects unsupported policy before the throwing backend");
    unchanged(unsupported, *unsupportedBaseline);
    bool rejected{};
    try {
        static_cast<void>(driveMovement(controller, escaping, dynamics, state, dt));
    } catch (const std::runtime_error&) {
        rejected = true;
    }
    require(rejected, "host error must propagate");
    unchanged(controller, *baseline);
    auto table = std::make_shared<NavigationReservations>();
    require(table->advance(1, 0) == ReservationStatus::success, "wait clock");
    const std::array hold{NavigationTimedPoint{start, 0}, NavigationTimedPoint{start, 2}};
    require(table->reserve(1, 1, .251F, hold).status == ReservationStatus::success,
            "wait admission");
    const auto execution = NavigationReservationExecution{}.source(table).owner(1, 1).body(.25F);
    GroundVehicleMotionModel vehicle;
    const auto wait =
        executeReservedDrivenMovement(controller, vehicle, dynamics, state, execution, dt);
    require(wait.waiting && wait.reservation.status == ReservationStatus::success
                && wait.driven.modelSteps == 0
                && wait.driven.next.motion.state.transform == state.motion.state.transform,
            "delayed departure must hold without model calls or cursor consumption");
    unchanged(controller, *baseline);
    state.motion.state.linearVelocity = {2, 0, 0};
    const auto refused =
        executeReservedDrivenMovement(controller, vehicle, dynamics, state, execution, dt);
    require(!refused.waiting && refused.reservation.status == ReservationStatus::conflict
                && !refused.driven.movement.valid,
            "moving body cannot be frozen to satisfy a wait");
    unchanged(controller, *baseline);
}
} // namespace
int main(int argc, char** argv) {
    try {
        if (argc == 3 && std::string_view(argv[1]) == "--recast-support") {
            test::driven_support_contract::recastCorpus(argv[2]);
            return 0;
        }
        const bool legacyOnly = argc == 2 && std::string_view(argv[1]) == "--legacy-contracts-only";
        require(
            argc == 1 || legacyOnly,
            "usage: driven-motion [--legacy-contracts-only | --recast-support fixture-directory]");
        NavigationEngine engine;
        require(
            static_cast<bool>(engine.buildVolume(TriangleSoup{}, {{-12, -12, -12}, {12, 12, 12}})),
            "world");
        reservedWorkContracts(engine);
        rejectionAndWait(engine);
        parkingIsHostCapture(engine);
        composedStepContracts(engine);
        test::driven_preview_contract::run(
            [&](Vec3 start, Vec3 goal) { return route(engine, start, goal); });
        test::driven_preparation_contract::run(
            [&](Vec3 start, Vec3 goal) { return route(engine, start, goal); });
        test::driven_response_contract::run(
            [&](Vec3 start, Vec3 goal) { return route(engine, start, goal); });
        for (bool flight : {false, true})
            for (bool reverse : {false, true})
                replay(engine, flight, reverse);
        if (!legacyOnly)
            test::driven_support_contract::run();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
