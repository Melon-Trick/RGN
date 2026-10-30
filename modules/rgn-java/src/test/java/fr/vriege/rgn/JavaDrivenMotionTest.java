package fr.vriege.rgn;

import fr.vriege.rgn.geometry.Bounds3;
import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.navigation.AgentProfile;
import fr.vriege.rgn.navigation.NavigationDomains;
import fr.vriege.rgn.navigation.coordination.MotionScheduleConfig;
import fr.vriege.rgn.navigation.coordination.ReservationExecution;
import fr.vriege.rgn.navigation.coordination.ReservationStatus;
import fr.vriege.rgn.navigation.coordination.TimedPoint;
import fr.vriege.rgn.navigation.engine.NavigationEngineConfig;
import fr.vriege.rgn.navigation.models.DrivenConfig;
import fr.vriege.rgn.navigation.models.DrivenReservationObservation;
import fr.vriege.rgn.navigation.models.DrivenState;
import fr.vriege.rgn.navigation.models.DrivenStatus;
import fr.vriege.rgn.navigation.models.MotionControl;
import fr.vriege.rgn.navigation.models.MotionState;
import fr.vriege.rgn.navigation.models.MotionStep;
import fr.vriege.rgn.navigation.movement.MovementControllerConfig;
import fr.vriege.rgn.navigation.movement.MovementPredictionMode;
import fr.vriege.rgn.navigation.movement.MovementState;
import fr.vriege.rgn.navigation.movement.MovementSupport;
import fr.vriege.rgn.navigation.query.PathResultStatus;
import fr.vriege.rgn.navigation.world.VolumeConfig;
import java.util.List;

final class JavaDrivenMotionTest {
    private JavaDrivenMotionTest() {}

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    @SuppressWarnings("try") // Reentrant close is deliberately rejected by the borrow contract.
    static void run() {
        var sdk = RGN.loadDefault();
        var bounds = new Bounds3(new Vec3(-12, -12, -4), new Vec3(12, 12, 4));
        var initial = new DrivenState(
                new MotionStep(
                        new MotionState(
                                new Vec3(-4, 0, 0), new Vec3(1, 0, 0), new Vec3(0, 0, 1), Vec3.ZERO, Vec3.ZERO, 0, 0),
                        Vec3.ZERO,
                        Vec3.ZERO,
                        0,
                        0,
                        false),
                MotionControl.defaults(),
                Vec3.ZERO,
                MovementSupport.UNKNOWN);
        float dt = 1f / 60f;
        var config = DrivenConfig.configure(c -> c.parking()
                .parkingSpeed(.001f)
                .parkingAngularSpeed(.001f)
                .driver(d -> d.horizon(.25f).predictionSteps(4).sweeps(2)));
        var schedule =
                MotionScheduleConfig.configure(c -> c.step(dt).steps(4096).hold(2));
        try (var volume = sdk.createVolume(
                        VolumeConfig.configure(bounds, c -> c.voxelSize(.5f).obstaclePadding(0)));
                var engine = sdk.createNavigationEngine(NavigationEngineConfig.defaults());
                var agent =
                        engine.agent(c -> c.flight().radius(.25f).height(.5f).speed(2));
                var controller = sdk.createMovementController(
                        AgentProfile.defaults().withDomains(List.of(NavigationDomains.VOLUME)),
                        MovementControllerConfig.defaults());
                var model = sdk.motionModels().groundVehicle();
                var table = sdk.reservations(c -> c.maximumPoints(10000))) {
            engine.addVolume(volume);
            agent.navigate(initial.motion().state().position(), new Vec3(4, 0, 0));
            try (var plan = agent.motionPlan()) {
                controller.setMotionPlan(plan);
            }
            for (var mode : MovementPredictionMode.values()) {
                try (var ordinary = sdk.createMovementController(
                        AgentProfile.defaults().withDomains(List.of(NavigationDomains.VOLUME)),
                        MovementControllerConfig.defaults().predictionMode(mode))) {
                    try (var plan = agent.motionPlan()) {
                        ordinary.setMotionPlan(plan);
                    }
                    if (mode == MovementPredictionMode.BRAKING_PREFIX) {
                        var progress = ordinary.progress();
                        var unsupported = ordinary.drive(model, initial, dt, config);
                        check(
                                unsupported.status() == DrivenStatus.UNSUPPORTED_PLAN
                                        && unsupported.modelSteps() == 0
                                        && ordinary.progress().equals(progress),
                                "ordinary-only prediction refuses driven execution atomically");
                    }
                    try (var copy = ordinary.snapshot()) {
                        var observed = MovementState.stationaryAt(
                                initial.motion().state().position());
                        var command = ordinary.update(observed, dt);
                        check(
                                command.valid() && command.equals(copy.update(observed, dt)),
                                "both prediction modes survive FFM construction and snapshot execution");
                    }
                }
            }
            var before = controller.progress();
            var predicted = controller.drivenSchedule(model, initial, config, schedule);
            check(predicted.status() == PathResultStatus.SUCCESS && predicted.steps() > 20, "Java physical preview");
            check(controller.progress().equals(before), "preview cannot advance progress");
            table.advance(1, 0);
            float body = AgentProfile.defaults().radius();
            var binding = ReservationExecution.of(table, 1, 1).body(body, Vec3.ZERO);
            check(
                    table.reserve(1, 1, body + .01f, predicted.points()).status() == ReservationStatus.SUCCESS,
                    "preview reservation");
            var state = initial;
            for (int i = 0; i < predicted.steps(); ++i) {
                table.advance(1, (double) i * dt);
                var moved = controller.reservedDrive(model, state, dt, config, binding);
                check(
                        moved.reservation().status() == ReservationStatus.SUCCESS && !moved.waiting(),
                        "actual model reserved step");
                state = moved.driven().next();
                if (i == 10)
                    check(!controller.progress().equals(before), "physical execution refreshes in-flight progress");
                check(
                        state.motion()
                                .state()
                                .position()
                                .equals(predicted.points().get(i + 1).position()),
                        "exact preview/execution parity");
            }
            check(state.equals(predicted.terminal()), "complete terminal model state parity");
            var recovered = table.recoverDriven(
                    List.of(new DrivenReservationObservation(controller, model, config, state, binding)),
                    c -> c.step(dt).steps(4096).hold(2).points(10000).brake(true));
            check(
                    recovered.status() == PathResultStatus.SUCCESS && controller.isBraking(),
                    "atomic physical group and braking policy");
            try (var fresh = sdk.createMovementController(
                    AgentProfile.defaults().withDomains(List.of(NavigationDomains.VOLUME)),
                    MovementControllerConfig.defaults())) {
                try (var plan = agent.motionPlan()) {
                    fresh.setMotionPlan(plan);
                }
                var free = fresh.drive(model, initial, dt, c -> c.parking());
                check(free.status() == DrivenStatus.ADVANCED && free.modelSteps() > 0, "fluent free physical step");
                var oldProgress = fresh.progress();
                try (var failing = sdk.motionModels().custom("borrow-all-close", (s, c, e, tick) -> {
                    table.close();
                    return MotionStep.defaults();
                })) {
                    check(table.advance(2, 100) == ReservationStatus.SUCCESS, "new epoch keeps monotonic time");
                    table.reserve(
                            2,
                            1,
                            body + .01f,
                            List.of(
                                    new TimedPoint(initial.motion().state().position(), 100),
                                    new TimedPoint(initial.motion().state().position(), 102)));
                    var currentBinding = ReservationExecution.of(table, 2, 1).body(body, Vec3.ZERO);
                    boolean rejected = false;
                    try {
                        table.recoverDriven(
                                List.of(new DrivenReservationObservation(
                                        fresh, failing, config, initial, currentBinding)),
                                c -> c.step(dt).steps(4096).points(10000));
                    } catch (RuntimeException expected) {
                        rejected = true;
                    }
                    check(
                            rejected && !table.isClosed() && fresh.progress().equals(oldProgress),
                            "callback cannot close borrowed group or advance live controller");
                }
            }
        }
    }
}
