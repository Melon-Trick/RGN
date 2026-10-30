package fr.vriege.rgn;

import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.navigation.NavigationDomains;
import fr.vriege.rgn.navigation.coordination.guidance.StationaryGroundBody;
import fr.vriege.rgn.navigation.coordination.guidance.StationaryGroundQuery;
import fr.vriege.rgn.navigation.coordination.guidance.StationaryGroundWork;
import fr.vriege.rgn.navigation.coordination.guidance.StationaryVisibilityPolicy;
import fr.vriege.rgn.navigation.query.PathResultStatus;
import fr.vriege.rgn.navigation.trajectory.TrajectoryConstraint;
import fr.vriege.rgn.navigation.trajectory.TrajectoryConstraintStamp;
import fr.vriege.rgn.navigation.world.ComputeBackend;
import fr.vriege.rgn.navigation.world.IncrementalAlgorithm;
import fr.vriege.rgn.navigation.world.IncrementalConfig;
import fr.vriege.rgn.runtime.ExecutionControl;
import fr.vriege.rgn.runtime.NativeException;
import fr.vriege.rgn.runtime.NativeStatus;
import java.util.ArrayList;
import java.util.Collections;

/** Shared native visibility, with the same 48 configurations as the C11 fixture. */
final class JavaDeferredVisibilityTest {
    private JavaDeferredVisibilityTest() {}

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    private static Vec3 point(float x, float y, float scale, int turn) {
        for (int i = 0; i < turn; ++i) {
            float old = x;
            x = -y;
            y = old;
        }
        return new Vec3(32 + x * scale, -16 + y * scale, 4);
    }

    private static StationaryGroundBody body(Vec3 p, float radius) {
        return new StationaryGroundBody(p, Vec3.ZERO, Vec3.ZERO, Vec3.ZERO, radius);
    }

    private static final class Oracle implements TrajectoryConstraint {
        int calls;

        @Override
        public TrajectoryConstraintStamp stamp() {
            return new TrajectoryConstraintStamp(NavigationDomains.GROUND, 1, 1);
        }

        @Override
        public boolean contains(Vec3 point) {
            return true;
        }

        @Override
        public boolean permitsSegment(Vec3 from, Vec3 to, float radius) {
            ++calls;
            return true;
        }
    }

    static void run(RGN sdk) {
        int variants = 0;
        for (float scale : new float[] {.5F, 1, 4})
            for (int turn = 0; turn < 4; ++turn)
                for (boolean reverse : new boolean[] {false, true})
                    for (var algorithm : new IncrementalAlgorithm[] {
                        IncrementalAlgorithm.REVERSE_LPA, IncrementalAlgorithm.D_STAR_LITE
                    }) {
                        try (var memory = sdk.retainedMemoryBudget(1048576)) {
                            var routing =
                                    new IncrementalConfig(64, 4096, 4096, algorithm, false, memory, ComputeBackend.CPU);
                            var obstacles = new ArrayList<StationaryGroundBody>();
                            for (int i = 0; i < 8; ++i)
                                obstacles.add(body(
                                        point(i == 0 ? 0 : 12 + i * 4, i == 0 ? 0 : 20, scale, turn), .5F * scale));
                            if (reverse) Collections.reverse(obstacles);
                            var query = new StationaryGroundQuery(
                                    body(point(reverse ? 5 : -5, 0, scale, turn), .25F * scale),
                                    point(reverse ? -5 : 5, 0, scale, turn),
                                    obstacles,
                                    .25F * scale,
                                    .1F * scale,
                                    9,
                                    64,
                                    routing,
                                    StationaryVisibilityPolicy.DEFERRED);
                            var oracle = new Oracle();
                            var result = sdk.proposeStationaryGroundRoute(
                                    query, oracle, StationaryGroundWork.empty(), ExecutionControl.defaults());
                            check(
                                    result.status() == PathResultStatus.SUCCESS
                                            && result.points().size() >= 2
                                            && result.work().pairChecks() <= 64
                                            && memory.info().usedBytes() == 0,
                                    "explicit native deferred policy respects the same quota");
                            System.out.println("Java deferred scale=" + scale + " turn=" + turn + " reversed=" + reverse
                                    + " algorithm=" + algorithm.ordinal() + " pairs="
                                    + result.work().pairChecks()
                                    + " expanded=" + result.expandedNodes());
                            var unsupported = new StationaryGroundQuery(
                                    query.mover(),
                                    query.target(),
                                    obstacles,
                                    query.clearanceRadius(),
                                    query.seedDeviation(),
                                    9,
                                    64,
                                    new IncrementalConfig(
                                            64,
                                            4096,
                                            4096,
                                            IncrementalAlgorithm.BATCH_BELLMAN_FORD,
                                            false,
                                            memory,
                                            ComputeBackend.CPU),
                                    StationaryVisibilityPolicy.DEFERRED);
                            oracle.calls = 0;
                            boolean refused = false;
                            try {
                                sdk.proposeStationaryGroundRoute(
                                        unsupported, oracle, StationaryGroundWork.empty(), ExecutionControl.defaults());
                            } catch (NativeException error) {
                                refused = error.status() == NativeStatus.NOT_SUPPORTED;
                            }
                            check(refused && oracle.calls == 0, "unsupported deferred batch has no fallback or oracle");
                            ++variants;
                        }
                    }
        check(variants == 48, "all deferred Java variants execute");
    }
}
