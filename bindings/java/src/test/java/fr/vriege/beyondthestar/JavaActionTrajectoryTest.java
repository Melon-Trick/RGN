package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.coordination.ReservationExecution;
import fr.vriege.beyondthestar.navigation.coordination.ReservationStatus;
import fr.vriege.beyondthestar.navigation.engine.NavigationTransitionMotion;
import fr.vriege.beyondthestar.navigation.movement.MovementState;
import fr.vriege.beyondthestar.navigation.query.PathResultStatus;
import fr.vriege.beyondthestar.navigation.trajectory.ActionTrajectory;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.util.List;
import java.util.concurrent.Callable;
import java.util.concurrent.Executors;
import java.util.stream.IntStream;

final class JavaActionTrajectoryTest {
    private JavaActionTrajectoryTest() {}

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    private static void custom() {
        var sdk = BeyondTheStars.loadDefault();
        try (var curve = sdk.actionTrajectory(
                        2,
                        t -> new MovementState(
                                new Vec3(t * t, 0, 0),
                                new Vec3(2 * t, 0, 0),
                                new Vec3(2, 0, 0),
                                Vec3.FORWARD,
                                Vec3.UP));
                var pool = Executors.newFixedThreadPool(4)) {
            check(
                    curve.sample(.5F).position().equals(new Vec3(.25F, 0, 0)),
                    "custom curve owns callback after factory return");
            var preview = curve.schedule(
                    .5F, settings -> settings.start(10).step(.25F).steps(8));
            check(preview.status() == PathResultStatus.SUCCESS && preview.steps() == 6, "native action preview");
            check(preview.terminal().position().equals(new Vec3(4, 0, 0)), "preview terminal");
            var step = curve.advance(.5F, .25F);
            check(
                    step.elapsedSeconds() == .75F
                            && !step.completed()
                            && step.state().position().equals(new Vec3(.5625F, 0, 0)),
                    "native playback clock");
            check(curve.advance(1.9F, 1).completed(), "playback clamps endpoint");
            check(
                    curve.schedule(0, settings -> settings.step(.25F).steps(8).hold(1))
                                    .status()
                            == PathResultStatus.INVALID_REQUEST,
                    "moving endpoint cannot invent a landing");

            try {
                var work = IntStream.range(0, 100)
                        .mapToObj(i -> (Callable<Boolean>)
                                () -> curve.sample(1).position().equals(new Vec3(1, 0, 0)))
                        .toList();
                for (var result : pool.invokeAll(work)) check(result.get(), "parallel Java callbacks");
            } catch (Exception failure) {
                throw new AssertionError(failure);
            }
        }
        var reference = new ActionTrajectory[1];
        try (var curve = sdk.actionTrajectory(2, t -> {
            if (t == 1) reference[0].close();
            if (t == .5F) throw new IllegalArgumentException("host curve failure");
            return MovementState.stationaryAt(new Vec3(t, 0, 0));
        })) {
            reference[0] = curve;
            for (float time : new float[] {.5F, 1}) {
                boolean refused = false;
                try {
                    curve.sample(time);
                } catch (IllegalStateException expected) {
                    refused = expected.getCause() != null;
                }
                check(refused && !curve.isClosed(), "host failure preserves borrowed curve");
            }
            check(curve.sample(0).position().equals(Vec3.ZERO), "failed callback does not poison next call");
        }
    }

    static void run() {
        custom();
        var sdk = BeyondTheStars.loadDefault();
        try (var curve = sdk.actionTrajectory(
                Vec3.ZERO,
                new Vec3(4, 0, 0),
                0,
                p -> p.motion(NavigationTransitionMotion.BALLISTIC)
                        .durationSeconds(2)
                        .gravity(new Vec3(0, 0, -2))
                        .entryDirection(new Vec3(1, 0, 1))
                        .maximumSpeed(3))) {
            check(curve.durationSeconds() == 2, "native duration");
            check(curve.sample(1).position().equals(new Vec3(2, 0, 1)), "native apex");
            check(curve.sample(2).velocity().equals(new Vec3(2, 0, -2)), "pre-contact velocity");
            try (var table = sdk.reservations(s -> s.maximumPoints(16))) {
                var schedule = curve.schedule(0, s -> s.start(10).step(.25F));
                table.advance(1, 10);
                check(
                        table.reserve(1, 1, .3F, schedule.points()).status() == ReservationStatus.SUCCESS,
                        "reserved action publication");
                var execution = ReservationExecution.of(table, 1, 1).body(.2F, Vec3.ZERO);
                var refusal = curve.advanceReserved(0, MovementState.stationaryAt(new Vec3(9, 0, 0)), .25F, execution);
                check(
                        refusal.step().isEmpty() && refusal.reservation().status() == ReservationStatus.CONFLICT,
                        "deviation does not publish an executable tick");
                var accepted = curve.advanceReserved(0, curve.sample(0), .25F, execution);
                check(
                        accepted.step()
                                .orElseThrow()
                                .state()
                                .position()
                                .equals(curve.sample(.25F).position()),
                        "reserved native proposal matches forecast after refusal");
            }
            boolean refused = false;
            try {
                curve.sample(Float.NaN);
            } catch (NativeException expected) {
                refused = expected.status() == NativeStatus.INVALID_ARGUMENT;
            }
            check(refused, "nonfinite time");
        }
        try (var rail = sdk.actionTrajectory(
                Vec3.ZERO,
                new Vec3(1, 1, 0),
                4,
                p -> p.motion(NavigationTransitionMotion.GUIDED)
                        .maximumSpeed(1)
                        .guidePoints(List.of(Vec3.ZERO, Vec3.ZERO, new Vec3(1, 0, 0), new Vec3(1, 1, 0))))) {
            check(
                    rail.durationSeconds() == 2 && rail.sample(1).velocity().equals(new Vec3(0, 1, 0)),
                    "native rail corner");
        }
    }
}
