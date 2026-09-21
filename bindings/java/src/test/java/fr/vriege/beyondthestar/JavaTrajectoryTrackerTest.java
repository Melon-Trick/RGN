package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.trajectory.SmoothingConfig;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryConfig;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryTracker;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryTrackingConfig;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryTrackingStatus;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.concurrent.atomic.AtomicReference;

final class JavaTrajectoryTrackerTest {
    private JavaTrajectoryTrackerTest() {}

    private static void check(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        var start = new Vec3(1, 1, 1);
        var goal = new Vec3(6, 1, 1);
        var reject = new AtomicBoolean();
        var attemptClose = new AtomicBoolean();
        var running = new AtomicReference<TrajectoryTracker>();
        var marker = new IllegalArgumentException("tracker smoothing rejection");
        try (var volume = sdk.createVolume(VolumeConfig.defaults(new Bounds3(Vec3.ZERO, new Vec3(8, 8, 8)), .5F));
                var path = volume.findPath(PathQuery.between(start, goal));
                var trajectory = volume.createTrajectory(
                        path,
                        TrajectoryConfig.defaults(),
                        SmoothingConfig.defaults().withStrategy(context -> {
                            if (reject.get()) throw marker;
                            if (attemptClose.get()) running.get().close();
                            return context.source();
                        }));
                var spatial = volume.spatialQueries();
                var provider = volume.captureProvider();
                var captured = provider.spatialQueries();
                var frozen = captured.tracker();
                var tracker = spatial.tracker(s -> s.maximumDeviation(.5F)
                        .targetMovementThreshold(.25F)
                        .projectionSpacing(.125F)
                        .maximumProjectionSamples(100))) {
            running.set(tracker);
            check(tracker.info().status() == TrajectoryTrackingStatus.INVALID, "initial state");
            check(
                    tracker.update(trajectory, start, goal).status() == TrajectoryTrackingStatus.RETARGETED,
                    "initial fit");
            for (int i = 0; i < 2; ++i)
                check(
                        tracker.update(trajectory, start, new Vec3(10, 1, 1)).status()
                                == TrajectoryTrackingStatus.REPLAN_REQUIRED,
                        "failed target cannot be cached");
            check(
                    tracker.update(trajectory, start, new Vec3(6, 1.1F, 1)).status()
                            == TrajectoryTrackingStatus.CURRENT,
                    "hysteresis first");
            check(
                    tracker.update(trajectory, start, new Vec3(6, 1.2F, 1)).status()
                            == TrajectoryTrackingStatus.CURRENT,
                    "hysteresis accumulated");
            var moved = new Vec3(6, 1.3F, 1);
            check(
                    tracker.update(trajectory, start, moved).status() == TrajectoryTrackingStatus.RETARGETED,
                    "cumulative threshold");
            check(trajectory.sample(trajectory.info().length()).position().equals(moved), "native curve updated");
            var endpoint = trajectory.sample(trajectory.info().length()).position();
            reject.set(true);
            try {
                tracker.update(trajectory, start, new Vec3(6, 2, 1));
                throw new AssertionError("lost host failure");
            } catch (IllegalStateException failure) {
                check(failure.getCause() == marker, "callback cause identity");
            }
            check(trajectory.sample(trajectory.info().length()).position().equals(endpoint), "failed fit keeps curve");
            reject.set(false);
            attemptClose.set(true);
            try {
                tracker.update(trajectory, start, new Vec3(6, 2, 1));
                throw new AssertionError("reentrant close");
            } catch (IllegalStateException failure) {
                check(failure.getCause() instanceof IllegalStateException, "borrow guard callback cause");
            }
            attemptClose.set(false);
            check(
                    !tracker.isClosed()
                            && tracker.update(trajectory, start, new Vec3(6, 2, 1))
                                            .status()
                                    == TrajectoryTrackingStatus.RETARGETED,
                    "retry after callback failure");
            tracker.reset();
            check(
                    tracker.info().status() == TrajectoryTrackingStatus.INVALID
                            && tracker.info().deviation() == 0,
                    "reset");
            // Freeze and live share the initial stamp but only the live source observes this edit.
            volume.setOccupied(12, 12, 12, true);
            check(
                    tracker.update(trajectory, start, new Vec3(6, 2, 1)).status()
                            == TrajectoryTrackingStatus.REPLAN_REQUIRED,
                    "live revision refusal");
            check(
                    frozen.update(trajectory, start, new Vec3(6, 2, 1)).status() == TrajectoryTrackingStatus.RETARGETED,
                    "retained frozen generation");
        }
        try (var volume = sdk.createVolume(VolumeConfig.defaults(new Bounds3(Vec3.ZERO, new Vec3(8, 8, 8)), .5F));
                var path = volume.findPath(PathQuery.between(start, goal));
                var trajectory = volume.createTrajectory(path, TrajectoryConfig.defaults())) {
            TrajectoryTracker owner;
            try (var spatial = volume.spatialQueries()) {
                owner = spatial.tracker(s -> s.maximumDeviation(.01F)
                        .projectionSpacing(Float.MIN_NORMAL)
                        .maximumProjectionSamples(5));
            }
            try (owner) {
                check(
                        owner.update(trajectory, new Vec3(3.5F, 1, 1), goal).status()
                                        == TrajectoryTrackingStatus.RETARGETED
                                && owner.info().deviation() < .01F,
                        "tiny spacing and source handle closure");
            }
            try (var spatial = volume.spatialQueries();
                    var single = spatial.tracker(s -> s.maximumProjectionSamples(1))) {
                check(
                        single.update(trajectory, start, goal).status() == TrajectoryTrackingStatus.RETARGETED,
                        "single projection");
            }
        }
        try {
            new TrajectoryTrackingConfig(1, .25F, 0, 1);
            throw new AssertionError("invalid spacing accepted");
        } catch (IllegalArgumentException expected) {
            /* Native configuration contract. */
        }
        System.out.println("Java trajectory tracker contracts passed");
    }
}
