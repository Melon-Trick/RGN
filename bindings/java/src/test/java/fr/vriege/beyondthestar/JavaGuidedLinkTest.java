package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngine;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngineConfig;
import fr.vriege.beyondthestar.navigation.engine.NavigationLink;
import fr.vriege.beyondthestar.navigation.engine.NavigationLinkConstraint;
import fr.vriege.beyondthestar.navigation.engine.NavigationTransitionMotion;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryConstraint;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryConstraintStamp;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.util.List;
import java.util.stream.IntStream;

/** Exercises real Java upcalls through C into the native guided-link validator. */
final class JavaGuidedLinkTest {
    private JavaGuidedLinkTest() {}

    private static final class Collision implements TrajectoryConstraint {
        private final NavigationEngine engine;
        private final Thread caller = Thread.currentThread();
        private final IllegalArgumentException failure = new IllegalArgumentException("host collision unavailable");
        private int mode;
        private int sweeps;
        private long revision;

        Collision(NavigationEngine engine) {
            this.engine = engine;
        }

        @Override
        public TrajectoryConstraintStamp stamp() {
            check(Thread.currentThread() == caller, "callback must stay on caller thread");
            if (mode == 1) throw failure;
            if (mode == 7) return null;
            return new TrajectoryConstraintStamp(7, 9, mode == 5 ? ++revision : 1);
        }

        @Override
        public boolean contains(Vec3 point) {
            if (mode == 2) throw failure;
            return point.y() == 1.0F;
        }

        @Override
        public boolean permitsSegment(Vec3 start, Vec3 end, float radius) {
            sweeps++;
            if (mode == 3) throw failure;
            if (mode == 6) engine.close();
            if (mode == 8) throw new AssertionError("host error");
            return mode != 4 && radius == 0.2F && start.y() == 1.0F && end.y() == 1.0F;
        }
    }

    static void run() {
        BeyondTheStars sdk = BeyondTheStars.loadDefault();
        try (var engine = sdk.createNavigationEngine();
                var left = sdk.createVolume(VolumeConfig.defaults(new Bounds3(Vec3.ZERO, new Vec3(2, 2, 2)), 0.5F));
                var right = sdk.createVolume(
                        VolumeConfig.defaults(new Bounds3(new Vec3(4, 0, 0), new Vec3(6, 2, 2)), 0.5F))) {
            var from = engine.addVolume(left);
            var to = engine.addVolume(right);
            var entry = new Vec3(1, 1, 1);
            var exit = new Vec3(5, 1, 1);
            var constraint = new NavigationLinkConstraint(
                    NavigationTransitionMotion.GUIDED,
                    new Vec3(1, 0, 0),
                    new Vec3(1, 0, 0),
                    1,
                    1,
                    5,
                    0,
                    Vec3.ZERO,
                    List.of(entry, new Vec3(3, 1, 1), exit));
            var link = new NavigationLink(from, to, entry, exit, 123, 12, true, true, 987654, constraint);
            var collision = new Collision(engine);
            long first = engine.links().addGuided(link, collision, 0.2F);
            check(first != 0 && collision.sweeps == 4, "native must perform one bidirectional sweep pass");
            for (int mode = 1; mode <= 8; mode++) {
                collision.mode = mode;
                try {
                    engine.connectGuided(link, collision, 0.2F);
                    throw new AssertionError("invalid collision must reject publication, mode=" + mode);
                } catch (RuntimeException exception) {
                    if (mode <= 3) check(exception == collision.failure, "original callback exception must survive");
                    if (mode == 4 || mode == 5)
                        check(exception instanceof NativeException, "native must reject geometry/staleness");
                    if (mode == 6)
                        check(
                                exception instanceof IllegalStateException && !engine.isClosed(),
                                "reentrant close must not destroy engine");
                    if (mode == 7)
                        check(exception instanceof NullPointerException, "null stamp must abort publication");
                    if (mode == 8) throw exception;
                } catch (AssertionError error) {
                    check(
                            mode == 8 && "host error".equals(error.getMessage()),
                            "only the host error may cross back to Java");
                }
            }
            collision.mode = 0;
            check(
                    engine.connectGuided(link, collision, 0.2F) == first + 1,
                    "all rejected callbacks must leave the graph unchanged and permit retry");
            try (var coverage =
                            sdk.createVolume(VolumeConfig.defaults(new Bounds3(Vec3.ZERO, new Vec3(6, 2, 2)), .5F));
                    var provider = coverage.captureProvider();
                    var path = provider.findPath(entry, exit);
                    var nativeOracle = provider.captureMotionConstraint(path)) {
                check(
                        engine.connectGuided(link, nativeOracle, .2F) == first + 2,
                        "retained native oracle uses the same guided validator");
            }
            try (var limited =
                    sdk.createNavigationEngine(NavigationEngineConfig.defaults().withMaximumRetainedBytes(8192))) {
                var limitedFrom = limited.addVolume(left);
                var limitedTo = limited.addVolume(right);
                var oversizedConstraint = new NavigationLinkConstraint(
                        constraint.motion(),
                        constraint.entryDirection(),
                        constraint.exitDirection(),
                        constraint.directionToleranceRadians(),
                        constraint.minimumSpeed(),
                        constraint.maximumSpeed(),
                        constraint.durationSeconds(),
                        constraint.gravity(),
                        IntStream.range(0, 1024)
                                .mapToObj(i -> new Vec3(1 + 4.0F * i / 1023, 1, 1))
                                .toList());
                var rejectedLink = new NavigationLink(
                        limitedFrom, limitedTo, entry, exit, 123, 12, true, true, 987654, oversizedConstraint);
                try {
                    limited.links().add(rejectedLink);
                    throw new AssertionError("link payload bypassed global memory admission");
                } catch (NativeException expected) {
                    check(
                            expected.status() == NativeStatus.OUT_OF_MEMORY,
                            "link admission refusal must survive C/Java transport");
                }
            }
            try (var empty =
                    sdk.createNavigationEngine(NavigationEngineConfig.defaults().withMaximumRetainedBytes(0))) {
                try {
                    empty.addVolume(left);
                    throw new AssertionError("provider metadata bypassed global memory admission");
                } catch (NativeException expected) {
                    check(
                            expected.status() == NativeStatus.BUDGET_EXCEEDED,
                            "provider metadata refusal must survive C/Java transport");
                }
            } catch (NativeException expected) {
                check(
                        expected.status() == NativeStatus.OUT_OF_MEMORY,
                        "empty native containers may themselves require admitted storage");
            }
        }
    }

    private static void check(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }
}
