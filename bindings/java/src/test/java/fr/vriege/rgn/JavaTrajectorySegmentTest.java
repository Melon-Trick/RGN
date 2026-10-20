package fr.vriege.rgn;

import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.navigation.trajectory.ClassifiedTrajectoryConstraint;
import fr.vriege.rgn.navigation.trajectory.RetainedTrajectoryConstraint;
import fr.vriege.rgn.navigation.trajectory.TrajectoryConstraint;
import fr.vriege.rgn.navigation.trajectory.TrajectoryConstraintStamp;
import fr.vriege.rgn.navigation.trajectory.TrajectorySegmentStatus;

/** Typed query provenance survives native retention and callback boundaries. */
final class JavaTrajectorySegmentTest {
    private JavaTrajectorySegmentTest() {}

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    private static final class Oracle implements ClassifiedTrajectoryConstraint {
        TrajectorySegmentStatus result = TrajectorySegmentStatus.PERMITTED;
        RuntimeException failure;
        int calls;

        public TrajectoryConstraintStamp stamp() {
            return new TrajectoryConstraintStamp(19, 17, 3);
        }

        public boolean contains(Vec3 point) {
            return true;
        }

        public TrajectorySegmentStatus classifySegment(Vec3 start, Vec3 end, float radius) {
            ++calls;
            if (failure != null) throw failure;
            return result;
        }
    }

    static void run() {
        var sdk = RGN.loadDefault();
        var legacy = new TrajectoryConstraint() {
            public TrajectoryConstraintStamp stamp() {
                return new TrajectoryConstraintStamp(19, 17, 3);
            }

            public boolean contains(Vec3 point) {
                return true;
            }

            public boolean permitsSegment(Vec3 start, Vec3 end, float radius) {
                return false;
            }
        };
        try (var kept = sdk.retainConstraint(legacy)) {
            check(
                    kept.classifySegment(Vec3.ZERO, Vec3.ZERO, 0) == TrajectorySegmentStatus.UNCLASSIFIED_REFUSAL,
                    "legacy false cannot authorize geometry-dependent retry");
        }
        var oracle = new Oracle();
        RetainedTrajectoryConstraint kept;
        try (var first = sdk.retainConstraint(oracle)) {
            kept = sdk.retainConstraint(first);
        }
        try (kept) {
            for (var status : TrajectorySegmentStatus.values()) {
                oracle.result = status;
                check(
                        kept.classifySegment(Vec3.ZERO, new Vec3(1, 0, 0), .1F) == status,
                        "typed result preserved through callback-view retention: " + status);
                check(
                        kept.permitsSegment(Vec3.ZERO, Vec3.ZERO, 0) == (status == TrajectorySegmentStatus.PERMITTED),
                        "permission agrees with typed result");
            }
            int before = oracle.calls;
            for (float invalid : new float[] {-1, Float.NaN, Float.POSITIVE_INFINITY}) {
                check(
                        kept.classifySegment(Vec3.ZERO, Vec3.ZERO, invalid) == TrajectorySegmentStatus.INVALID_REQUEST,
                        "invalid request classified before callback");
            }
            check(oracle.calls == before, "invalid requests spend no host calls");
            var original = new IllegalArgumentException("typed host refusal");
            oracle.failure = original;
            try {
                kept.classifySegment(Vec3.ZERO, Vec3.ZERO, 0);
                throw new AssertionError("host exception swallowed");
            } catch (IllegalStateException error) {
                check(error.getCause() == original, "original host failure retained");
            }
            oracle.failure = null;
            oracle.result = null;
            try {
                kept.classifySegment(Vec3.ZERO, Vec3.ZERO, 0);
                throw new AssertionError("null typed result accepted");
            } catch (IllegalStateException error) {
                check(error.getCause() instanceof NullPointerException, "null result rejects the call");
            }
            oracle.result = TrajectorySegmentStatus.PERMITTED;
            check(
                    kept.classifySegment(Vec3.ZERO, Vec3.ZERO, 0) == TrajectorySegmentStatus.PERMITTED,
                    "completed callback does not keep a sticky failure");
        }
    }
}
