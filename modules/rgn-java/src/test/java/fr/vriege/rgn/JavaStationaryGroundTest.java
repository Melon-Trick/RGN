package fr.vriege.rgn;

import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.navigation.NavigationDomains;
import fr.vriege.rgn.navigation.coordination.guidance.StationaryGroundBody;
import fr.vriege.rgn.navigation.coordination.guidance.StationaryGroundQuery;
import fr.vriege.rgn.navigation.coordination.guidance.StationaryGroundResult;
import fr.vriege.rgn.navigation.coordination.guidance.StationaryGroundWork;
import fr.vriege.rgn.navigation.query.PathResultStatus;
import fr.vriege.rgn.navigation.trajectory.TrajectoryConstraint;
import fr.vriege.rgn.navigation.trajectory.TrajectoryConstraintStamp;
import fr.vriege.rgn.navigation.world.ComputeBackend;
import fr.vriege.rgn.navigation.world.IncrementalAlgorithm;
import fr.vriege.rgn.navigation.world.IncrementalConfig;
import fr.vriege.rgn.runtime.ExecutionControl;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

/** Same finite input family as the C11 fixture, plus real scoped callback failures. */
final class JavaStationaryGroundTest {
    private JavaStationaryGroundTest() {}

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    private static Vec3 place(float x, float y, float scale, int turn) {
        for (int i = 0; i < turn; ++i) {
            float old = x;
            x = -y;
            y = old;
        }
        return new Vec3(32 + scale * x, -16 + scale * y, 4);
    }

    private static StationaryGroundBody body(Vec3 position, float radius) {
        return new StationaryGroundBody(position, Vec3.ZERO, Vec3.ZERO, Vec3.ZERO, radius);
    }

    private static StationaryGroundBody offsetBody(Vec3 position, float radius, float x, float y, float z) {
        return new StationaryGroundBody(position, Vec3.ZERO, Vec3.ZERO, new Vec3(x, y, z), radius);
    }

    private static void emit(
            String family,
            float scale,
            int turn,
            boolean reverse,
            IncrementalAlgorithm algorithm,
            StationaryGroundResult result) {
        var text = new StringBuilder(family)
                .append(',')
                .append(scale)
                .append(',')
                .append(turn)
                .append(',')
                .append(reverse ? 1 : 0)
                .append(',')
                .append(algorithm.ordinal())
                .append(',')
                .append(result.status().ordinal())
                .append(',')
                .append(result.work().broadVisits())
                .append(',')
                .append(result.work().pairChecks())
                .append(',')
                .append(result.work().terrainChecks())
                .append(',')
                .append(result.expandedNodes())
                .append(',')
                .append(result.points().size());
        for (var point : result.points())
            text.append(',')
                    .append(point.x())
                    .append(',')
                    .append(point.y())
                    .append(',')
                    .append(point.z());
        System.out.println(text);
    }

    private static final class Oracle implements TrajectoryConstraint {
        final Thread caller = Thread.currentThread();
        final RuntimeException failure = new IllegalStateException("original stationary oracle failure");
        long revision = 1;
        boolean change, deny, fail;

        @Override
        public TrajectoryConstraintStamp stamp() {
            check(caller == Thread.currentThread(), "synchronous caller-thread stamp");
            return new TrajectoryConstraintStamp(NavigationDomains.GROUND, 7, revision);
        }

        @Override
        public boolean contains(Vec3 point) {
            return true;
        }

        @Override
        public boolean permitsSegment(Vec3 from, Vec3 to, float radius) {
            check(caller == Thread.currentThread(), "synchronous caller-thread sweep");
            if (fail) throw failure;
            if (change) ++revision;
            return !deny;
        }
    }

    static void run() {
        var sdk = RGN.loadDefault();
        JavaDeferredVisibilityTest.run(sdk);
        projected(sdk);
        for (float scale : new float[] {.5F, 1, 8})
            for (int turn = 0; turn < 4; ++turn)
                for (boolean reverse : new boolean[] {false, true})
                    for (var algorithm : IncrementalAlgorithm.values()) {
                        try (var memory = sdk.retainedMemoryBudget(1048576)) {
                            var routing =
                                    new IncrementalConfig(64, 256, 4096, algorithm, false, memory, ComputeBackend.CPU);
                            var values = new ArrayList<>(List.of(
                                    offsetBody(place(0, 0, scale, turn), scale, .25F * scale, 0, .5F * scale),
                                    offsetBody(
                                            place(0, 4, scale, turn),
                                            scale,
                                            -.125F * scale,
                                            .125F * scale,
                                            .25F * scale)));
                            if (reverse) Collections.reverse(values);
                            var query = new StationaryGroundQuery(
                                    offsetBody(
                                            place(-4, 0, scale, turn),
                                            .25F * scale,
                                            .125F * scale,
                                            -.0625F * scale,
                                            .5F * scale),
                                    place(4, 0, scale, turn),
                                    values,
                                    .125F * scale,
                                    .05F * scale,
                                    3,
                                    100000,
                                    routing);
                            values.clear();
                            var oracle = new Oracle();
                            var result = sdk.proposeStationaryGroundRoute(
                                    query,
                                    oracle,
                                    StationaryGroundWork.empty(),
                                    ExecutionControl.defaults().memory(memory));
                            check(
                                    result.status() == PathResultStatus.SUCCESS
                                            && result.points().size() >= 3,
                                    "same native stationary geometry family");
                            check(
                                    result.points()
                                                    .getFirst()
                                                    .equals(query.mover().position())
                                            && result.points().getLast().equals(query.target()),
                                    "exact native endpoints");
                            check(
                                    result.expandedNodes() > 0
                                            && result.work().pairChecks() > 0
                                            && memory.info().usedBytes() == 0,
                                    "work retained, scratch released");
                            emit("ground-parity", scale, turn, reverse, algorithm, result);
                            oracle.change = true;
                            var stale = sdk.proposeStationaryGroundRoute(
                                    query,
                                    oracle,
                                    result.work(),
                                    ExecutionControl.defaults().memory(memory));
                            check(
                                    stale.status() == PathResultStatus.STALE_VOLUME
                                            && stale.points().isEmpty(),
                                    "stale callback cannot publish a prefix");
                            check(
                                    Long.compareUnsigned(
                                                    stale.work().pairChecks(),
                                                    result.work().pairChecks())
                                            >= 0,
                                    "work consumed before refusal is not refunded");
                        }
                    }
        passages(
                sdk,
                new Passage(
                        "neck-parity",
                        new Vec3(45.5906296F, -10.2597475F, .200000048F),
                        new Vec3(45.F, -7.5999999F, .200000048F),
                        new Vec3(46.1907463F, -10.2422333F, .199999988F),
                        new Vec3(44.9903297F, -10.2476282F, .200000048F)));
        passages(
                sdk,
                new Passage(
                        "endpoint-parity",
                        new Vec3(-13.9607239F, 1.25306535F, .200000048F),
                        new Vec3(-20.F, .600000024F, .200000048F),
                        new Vec3(-13.7598906F, 1.81857085F, .200000048F),
                        new Vec3(-13.7561512F, .617842734F, .200000048F)));
        failures(sdk);
    }

    private static void projected(RGN sdk) {
        for (float scale : new float[] {.5F, 1, 2})
            for (int turn = 0; turn < 4; ++turn)
                for (boolean reverse : new boolean[] {false, true})
                    for (var algorithm : IncrementalAlgorithm.values()) {
                        try (var memory = sdk.retainedMemoryBudget(1048576)) {
                            var from = place(-4, -4, scale, turn);
                            var to = place(4, 4, scale, turn);
                            var obstacles = new ArrayList<>(List.of(
                                    offsetBody(place(2, -2, scale, turn), .1F * scale, 0, 0, .25F * scale),
                                    offsetBody(place(-2, 2, scale, turn), .1F * scale, 0, 0, .25F * scale)));
                            if (reverse) {
                                var endpoint = from;
                                from = to;
                                to = endpoint;
                                Collections.reverse(obstacles);
                            }
                            var query = new StationaryGroundQuery(
                                    offsetBody(from, .1F * scale, 0, 0, .25F * scale),
                                    to,
                                    obstacles,
                                    0,
                                    .05F * scale,
                                    3,
                                    1,
                                    new IncrementalConfig(64, 256, 4096, algorithm, false, memory, ComputeBackend.CPU));
                            var result = sdk.proposeStationaryGroundRoute(
                                    query,
                                    new Oracle(),
                                    StationaryGroundWork.empty(),
                                    ExecutionControl.defaults().memory(memory));
                            check(
                                    result.status() == PathResultStatus.SUCCESS
                                            && result.points().equals(List.of(from, to))
                                            && result.work().broadVisits() == 2
                                            && result.work().pairChecks() == 0
                                            && result.work().terrainChecks() == 1
                                            && result.expandedNodes() == 0
                                            && memory.info().usedBytes() == 0,
                                    "projected native clearance preserves endpoints with one narrow credit available");
                            emit("projected-parity", scale, turn, reverse, algorithm, result);
                        }
                    }
    }

    private static Vec3 neckPose(float x, float y, float z, float scale, int turn) {
        for (int i = 0; i < turn; ++i) {
            float old = x;
            x = -y;
            y = old;
        }
        return new Vec3(x * scale, y * scale, z * scale);
    }

    private record Passage(String family, Vec3 source, Vec3 target, Vec3 first, Vec3 second) {}

    private static Vec3 neckPose(Vec3 point, float scale, int turn) {
        return neckPose(point.x(), point.y(), point.z(), scale, turn);
    }

    private static void passages(RGN sdk, Passage fixture) {
        for (float scale : new float[] {.5F, 1, 2})
            for (int turn = 0; turn < 4; ++turn)
                for (boolean reverse : new boolean[] {false, true})
                    for (var algorithm : IncrementalAlgorithm.values()) {
                        try (var memory = sdk.retainedMemoryBudget(1048576)) {
                            var routing =
                                    new IncrementalConfig(64, 4096, 4096, algorithm, false, memory, ComputeBackend.CPU);
                            float radius = .300000012F * scale;
                            var mover = offsetBody(neckPose(fixture.source(), scale, turn), radius, 0, 0, radius);
                            var obstacles = new ArrayList<>(List.of(
                                    offsetBody(neckPose(fixture.first(), scale, turn), radius, 0, 0, radius),
                                    offsetBody(neckPose(fixture.second(), scale, turn), radius, 0, 0, radius)));
                            if (reverse) Collections.reverse(obstacles);
                            var query = new StationaryGroundQuery(
                                    mover,
                                    neckPose(fixture.target(), scale, turn),
                                    obstacles,
                                    0,
                                    .0250000004F * scale,
                                    3,
                                    100000,
                                    routing);
                            var result = sdk.proposeStationaryGroundRoute(
                                    query,
                                    new Oracle(),
                                    StationaryGroundWork.empty(),
                                    ExecutionControl.defaults().memory(memory));
                            check(
                                    result.status() == PathResultStatus.SUCCESS
                                            && result.points().size() > 2,
                                    "native finite passage proposals are available through Java");
                            check(
                                    result.points().getFirst().equals(mover.position())
                                            && result.points().getLast().equals(query.target())
                                            && memory.info().usedBytes() == 0,
                                    "exact neck endpoints and retired native storage");
                            emit(fixture.family(), scale, turn, reverse, algorithm, result);
                        }
                    }
    }

    private static void failures(RGN sdk) {
        try (var memory = sdk.retainedMemoryBudget(1048576);
                var tiny = sdk.retainedMemoryBudget(1);
                var empty = sdk.retainedMemoryBudget(0);
                var cancellation = sdk.cancellationToken()) {
            var routing = new IncrementalConfig(
                    64, 256, 4096, IncrementalAlgorithm.REVERSE_LPA, false, memory, ComputeBackend.CPU);
            var query = new StationaryGroundQuery(
                    body(new Vec3(-4, 0, 0), .25F),
                    new Vec3(4, 0, 0),
                    List.of(body(Vec3.ZERO, 1)),
                    0,
                    0,
                    2,
                    100000,
                    routing);
            var oracle = new Oracle();
            cancellation.cancel();
            check(
                    sdk.proposeStationaryGroundRoute(
                                            query,
                                            oracle,
                                            StationaryGroundWork.empty(),
                                            ExecutionControl.defaults().cancellation(cancellation))
                                    .status()
                            == PathResultStatus.CANCELLED,
                    "native cancellation");
            var small = new StationaryGroundQuery(
                    query.mover(),
                    query.target(),
                    query.obstacles(),
                    0,
                    0,
                    2,
                    100000,
                    new IncrementalConfig(
                            64, 256, 4096, IncrementalAlgorithm.REVERSE_LPA, false, tiny, ComputeBackend.CPU));
            check(
                    sdk.proposeStationaryGroundRoute(
                                                    small,
                                                    oracle,
                                                    StationaryGroundWork.empty(),
                                                    ExecutionControl.defaults())
                                            .status()
                                    == PathResultStatus.BUDGET_EXCEEDED
                            && tiny.info().usedBytes() == 0,
                    "native transport admission refusal");
            var fine = new StationaryGroundQuery(
                    query.mover(),
                    query.target(),
                    query.obstacles(),
                    0,
                    0,
                    2,
                    100000,
                    new IncrementalConfig(
                            64, 256, 4096, IncrementalAlgorithm.REVERSE_LPA, true, memory, ComputeBackend.CPU));
            var unsupported = sdk.proposeStationaryGroundRoute(
                    fine, oracle, StationaryGroundWork.empty(), ExecutionControl.defaults());
            check(
                    unsupported.status() == PathResultStatus.INVALID_REQUEST
                            && unsupported.points().isEmpty(),
                    "provider-only fine capture is refused explicitly");
            var direct = new StationaryGroundQuery(query.mover(), query.target(), List.of(), 0, 0, 1, 0, routing);
            var crossing = sdk.proposeStationaryGroundRoute(
                    direct, oracle, new StationaryGroundWork(0, 0, Long.MAX_VALUE), ExecutionControl.defaults());
            check(
                    crossing.status() == PathResultStatus.SUCCESS
                            && crossing.work().broadVisits() == 0
                            && crossing.work().terrainChecks() == Long.MIN_VALUE,
                    "unsigned counter crossing preserves every native bit");
            var overflow = sdk.proposeStationaryGroundRoute(
                    direct, oracle, new StationaryGroundWork(0, 0, -1L), ExecutionControl.defaults());
            check(
                    overflow.status() == PathResultStatus.BUDGET_EXCEEDED
                            && overflow.points().isEmpty()
                            && overflow.work().terrainChecks() == -1L
                            && memory.info().usedBytes() == 0,
                    "native uint64 overflow refuses without wrap or quota refund");
            var mismatch = new StationaryGroundQuery(
                    query.mover(),
                    query.target(),
                    query.obstacles(),
                    0,
                    0,
                    2,
                    100000,
                    new IncrementalConfig(
                            64, 256, 4096, IncrementalAlgorithm.REVERSE_LPA, false, empty, ComputeBackend.CPU));
            check(
                    sdk.proposeStationaryGroundRoute(
                                                    mismatch,
                                                    oracle,
                                                    StationaryGroundWork.empty(),
                                                    ExecutionControl.defaults().memory(tiny))
                                            .status()
                                    == PathResultStatus.INVALID_REQUEST
                            && empty.info().usedBytes() == 0
                            && tiny.info().usedBytes() == 0,
                    "incompatible ledgers refused before any transport staging");
            oracle.fail = true;
            boolean restored = false;
            try {
                sdk.proposeStationaryGroundRoute(
                        query, oracle, StationaryGroundWork.empty(), ExecutionControl.defaults());
            } catch (RuntimeException expected) {
                restored = expected == oracle.failure;
            }
            check(restored && memory.info().usedBytes() == 0, "original host failure and released scratch");
        }
    }
}
