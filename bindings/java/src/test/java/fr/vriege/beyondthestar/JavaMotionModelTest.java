package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.models.GroundVehicleMotionConfig;
import fr.vriege.beyondthestar.navigation.models.MotionControl;
import fr.vriege.beyondthestar.navigation.models.MotionDriverConfig;
import fr.vriege.beyondthestar.navigation.models.MotionEnvironment;
import fr.vriege.beyondthestar.navigation.models.MotionModel;
import fr.vriege.beyondthestar.navigation.models.MotionState;
import fr.vriege.beyondthestar.navigation.models.MotionStep;
import fr.vriege.beyondthestar.navigation.models.SixDofMotionConfig;
import fr.vriege.beyondthestar.runtime.NativeException;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.concurrent.atomic.AtomicInteger;

final class JavaMotionModelTest {
    private JavaMotionModelTest() {}

    static void run() {
        var models = BeyondTheStars.loadDefault().motionModels();
        var state = MotionState.defaults();
        var control = new MotionControl(.6f, 0, .05f, .01f, .02f, 0, .2f);
        var environment = MotionEnvironment.defaults();
        try (var vehicle = models.groundVehicle();
                var configured = models.groundVehicle(GroundVehicleMotionConfig.defaults());
                var flight = models.sixDof();
                var flightConfig = models.sixDof(SixDofMotionConfig.defaults());
                var vehicleBuilder = models.groundVehicle(c -> c.mass(1400)
                        .gearRatios(GroundVehicleMotionConfig.defaults().gearRatios()));
                var flightBuilder = models.sixDof(c -> c.mass(1000).gravityScale(1))) {
            var brake = new MotionControl(0, 1, 0, 0, 0, 0, 0);
            for (float speed : new float[] {0, .005f, -.005f}) {
                var brakingState =
                        new MotionState(Vec3.ZERO, Vec3.FORWARD, Vec3.UP, new Vec3(speed, 0, 0), Vec3.ZERO, 0, 0);
                check(
                        vehicle.step(brakingState, brake, environment, .5f)
                                        .state()
                                        .linearVelocity()
                                        .lengthSquared()
                                < 1.e-14f,
                        "passive vehicle brake must never create reverse propulsion");
            }
            var sliding = new MotionState(Vec3.ZERO, Vec3.FORWARD, Vec3.UP, new Vec3(0, 1, 0), Vec3.ZERO, 0, 0);
            var grip = vehicle.step(sliding, MotionControl.defaults(), environment, 1.f / 60);
            check(
                    grip.state().linearVelocity().y() < 1
                            && grip.state().linearVelocity().y() >= 0,
                    "vehicle contact must dissipate lateral slip");
            check(
                    grip.linearAcceleration().lengthSquared()
                            <= environment.gravity().lengthSquared()
                                            * environment.surfaceFriction()
                                            * environment.surfaceFriction()
                                    + 1.e-4f,
                    "contact acceleration is bounded by adhesion");
            var ice = new MotionEnvironment(
                    environment.gravity(), environment.surfaceNormal(), 0, environment.fluidDensity(), true);
            check(
                    vehicle.step(sliding, brake, ice, 1.f / 60)
                            .state()
                            .linearVelocity()
                            .equals(sliding.linearVelocity()),
                    "zero adhesion must preserve lateral momentum");
            var driverConfig = MotionDriverConfig.configure(c -> c.horizon(.1f)
                    .predictionSteps(2)
                    .sweeps(1)
                    .orientationWeight(.2)
                    .angularVelocityWeight(.04));
            var driverState = MotionState.defaults();
            var driverControl = new MotionControl(0, 0, 0, 0, 0, 0, 0);
            for (float speed : new float[] {3, .01f, 0}) {
                for (int tick = 0; tick < 20; ++tick) {
                    var result = vehicle.drive(
                            driverState, driverControl, new Vec3(speed, 0, 0), .02f, environment, driverConfig);
                    var configuredResult = vehicle.drive(
                            driverState,
                            driverControl,
                            new Vec3(speed, 0, 0),
                            .02f,
                            environment,
                            c -> c.horizon(.1f)
                                    .predictionSteps(2)
                                    .sweeps(1)
                                    .orientationWeight(.2)
                                    .angularVelocityWeight(.04));
                    check(result.equals(configuredResult), "driver fluent configuration parity");
                    check(
                            result.motion().equals(vehicle.step(driverState, result.control(), environment, .02f)),
                            "driver must return actual integrated model output");
                    check(result.modelSteps() > 0 && result.modelSteps() <= 199, "bounded actuator calls");
                    driverState = result.motion().state();
                    driverControl = result.control();
                }
            }
            check(vehicle.name().equals("ground-vehicle") && flight.name().equals("six-dof"), "model names");
            for (int i = 0; i < 1000; i++) {
                var first = vehicle.step(state, control, environment, .002f);
                check(first.equals(configured.step(state, control, environment, .002f)), "vehicle defaults drift");
                check(first.equals(vehicleBuilder.step(state, control, environment, .002f)), "vehicle builder drift");
                check(
                        flight.step(state, control, environment, .002f)
                                .equals(flightConfig.step(state, control, environment, .002f)),
                        "flight defaults drift");
                check(
                        flight.step(state, control, environment, .002f)
                                .equals(flightBuilder.step(state, control, environment, .002f)),
                        "flight builder drift");
                state = first.state();
            }
        }
        try (var unpowered = models.groundVehicle(c -> c.aerodynamicDrag(0).rollingResistance(0))) {
            var turning = new MotionState(Vec3.ZERO, Vec3.FORWARD, Vec3.UP, new Vec3(3, 0, 0), Vec3.ZERO, 0, 0);
            var steering = new MotionControl(0, 0, 1, 0, 0, 0, 0);
            for (int tick = 0; tick < 120; ++tick) {
                var next = unpowered.step(turning, steering, environment, .01f);
                check(
                        next.state().linearVelocity().lengthSquared()
                                <= turning.linearVelocity().lengthSquared() + 1.e-5f,
                        "unpowered steering must not inject kinetic energy");
                turning = next.state();
            }
        }
        expectFailure(() -> models.sixDof(c -> c.mass(-1)), "invalid mass accepted");
        expectFailure(() -> models.sixDof(c -> c.maximumThrust(Float.POSITIVE_INFINITY)), "infinite thrust accepted");
        expectFailure(() -> models.groundVehicle(c -> c.mass(Float.POSITIVE_INFINITY)), "infinite mass accepted");
        try (var space = models.sixDof(c -> c.mass(10)
                .inertia(new Vec3(1, 2, 3))
                .maximumThrust(10)
                .maximumLift(0)
                .wingArea(0)
                .liftCoefficient(0)
                .dragCoefficient(0)
                .maximumControlTorque(Vec3.ZERO)
                .stallSpeed(0)
                .gravityScale(0))) {
            var step = space.step(MotionState.defaults(), new MotionControl(1, 0, 0, 0, 0, 0, 0), environment, .5f);
            check(
                    step.linearAcceleration().equals(new Vec3(1, 0, 0))
                            && step.state().linearVelocity().equals(new Vec3(.5f, 0, 0))
                            && step.state().position().equals(new Vec3(.25f, 0, 0)),
                    "configured free-space dynamics");
        }
        AtomicInteger calls = new AtomicInteger();
        AtomicBoolean fail = new AtomicBoolean();
        try (var registry = models.registry()) {
            var custom = models.custom("host.dash", (s, c, e, dt) -> {
                calls.incrementAndGet();
                if (fail.get()) throw new IllegalArgumentException("host motion marker");
                return new MotionStep(
                        new MotionState(
                                new Vec3(
                                        s.position().x() + 2 * dt,
                                        s.position().y(),
                                        s.position().z()),
                                s.forward(),
                                s.up(),
                                s.linearVelocity(),
                                s.angularVelocity(),
                                s.engineSpeedRadians(),
                                s.gear()),
                        Vec3.ZERO,
                        Vec3.ZERO,
                        0,
                        0,
                        false);
            });
            registry.register(42, custom);
            registry.register(1, custom);
            expectFailure(() -> registry.register(42, custom), "duplicate id accepted");
            check(registry.ids().length == 2 && registry.ids()[0] == 1, "sorted ids");
            try (var retained = registry.resolve(42).orElseThrow()) {
                check(retained.name().equals("host.dash"), "resolved model name");
                custom.close();
                registry.clear();
                check(registry.resolve(42).isEmpty() && !registry.unregister(42), "removed id still resolves");
                var next = retained.step(MotionState.defaults(), control, environment, .5f);
                check(next.state().position().x() == 1 && calls.get() == 1, "resolved callback lifetime");
                calls.set(0);
                var preview = retained.drive(
                        MotionState.defaults(),
                        control,
                        Vec3.ZERO,
                        .1f,
                        environment,
                        c -> c.predictionSteps(1).sweeps(1));
                check(preview.modelSteps() == calls.get(), "custom driver accounting and retained lifetime");
                fail.set(true);
                try {
                    retained.step(MotionState.defaults(), control, environment, .5f);
                    throw new AssertionError("callback failure ignored");
                } catch (IllegalStateException failure) {
                    check(
                            failure.getCause() != null
                                    && "host motion marker"
                                            .equals(failure.getCause().getMessage()),
                            "callback cause lost after resolve");
                }
                fail.set(false);
                check(
                        retained.step(MotionState.defaults(), control, environment, .5f)
                                .equals(next),
                        "failure contaminated next call");
            }
        }
        MotionModel[] current = new MotionModel[1];
        current[0] = models.custom("reentrant.close", (s, c, e, dt) -> {
            current[0].close();
            return MotionStep.defaults();
        });
        try (var model = current[0]) {
            expectFailure(
                    () -> model.step(MotionState.defaults(), control, environment, .1f), "reentrant close accepted");
            check(!model.isClosed(), "callback destroyed borrowed model");
        }
        try (var model = models.custom(
                "invalid.result", (s, c, e, dt) -> new MotionStep(s, Vec3.ZERO, Vec3.ZERO, Float.NaN, 0, false))) {
            expectFailure(
                    () -> model.step(MotionState.defaults(), control, environment, .1f), "nonfinite result accepted");
        }
    }

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    private static void expectFailure(Runnable call, String message) {
        try {
            call.run();
            throw new AssertionError(message);
        } catch (NativeException | IllegalArgumentException | IllegalStateException expected) {
        }
    }
}
