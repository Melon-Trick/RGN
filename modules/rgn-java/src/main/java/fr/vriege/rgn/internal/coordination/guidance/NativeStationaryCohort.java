package fr.vriege.rgn.internal.coordination.guidance;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.rgn.internal.calls.NativeFunctions;
import fr.vriege.rgn.internal.execution.NativeExecutionControl;
import fr.vriege.rgn.internal.framework.abi.NativeAbi;
import fr.vriege.rgn.internal.framework.memory.NativeStructures;
import fr.vriege.rgn.internal.framework.ownership.NativeHandles;
import fr.vriege.rgn.internal.geometry.NativeGeometry;
import fr.vriege.rgn.internal.motion.constraints.NativeTrajectoryConstraint;
import fr.vriege.rgn.internal.motion.control.NativeControllerCodec;
import fr.vriege.rgn.internal.motion.schedule.NativeMotionSchedules;
import fr.vriege.rgn.internal.motion.schedule.NativeTimedPoints;
import fr.vriege.rgn.internal.planning.incremental.NativeIncremental;
import fr.vriege.rgn.navigation.coordination.TimedPoint;
import fr.vriege.rgn.navigation.coordination.guidance.PreparedStationaryCohort;
import fr.vriege.rgn.navigation.coordination.guidance.StationaryCohortGrant;
import fr.vriege.rgn.navigation.coordination.guidance.StationaryCohortInfo;
import fr.vriege.rgn.navigation.coordination.guidance.StationaryCohortInitialConflict;
import fr.vriege.rgn.navigation.coordination.guidance.StationaryCohortMember;
import fr.vriege.rgn.navigation.coordination.guidance.StationaryCohortReceipt;
import fr.vriege.rgn.navigation.coordination.guidance.StationaryGroundBody;
import fr.vriege.rgn.navigation.movement.MovementPreparationStatus;
import fr.vriege.rgn.navigation.movement.PreparedMovement;
import fr.vriege.rgn.navigation.trajectory.TrajectoryConstraintStamp;
import fr.vriege.rgn.runtime.ExecutionControl;
import fr.vriege.rgn.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.List;
import java.util.Objects;
import java.util.Optional;

/** Owned-cohort transport only; capture, order search, physics and certification remain native. */
public final class NativeStationaryCohort {
    private NativeStationaryCohort() {}

    public static PreparedStationaryCohort prepare(
            NativeFunctions runtime,
            List<StationaryCohortMember> requested,
            List<StationaryGroundBody> observations,
            StationaryCohortGrant grant,
            ExecutionControl execution) {
        var members = List.copyOf(requested);
        var fixed = List.copyOf(observations);
        Objects.requireNonNull(grant);
        Objects.requireNonNull(execution.memoryBudget(), "explicit cohort ledger required");
        var resources = new ArrayList<NativeResource>();
        var controls = new ArrayList<ExecutionControl>();
        controls.add(execution);
        for (var member : members) {
            resources.add(member.configuration());
            resources.add(member.terrain());
            if (member.routing().memoryBudget() != null)
                resources.add(member.routing().memoryBudget());
            controls.add(member.execution());
        }
        return NativeResource.borrowAll(
                runtime,
                resources,
                handles -> NativeExecutionControl.withControls(
                        runtime,
                        controls,
                        controlRows -> NativeTrajectoryConstraint.checked(() -> {
                            try (var arena = Arena.ofConfined()) {
                                return execute(runtime, arena, members, fixed, grant, handles, controlRows);
                            }
                        })));
    }

    private static PreparedStationaryCohort execute(
            NativeFunctions runtime,
            Arena arena,
            List<StationaryCohortMember> members,
            List<StationaryGroundBody> fixed,
            StationaryCohortGrant grant,
            List<MemorySegment> handles,
            List<MemorySegment> controls) {
        // N members, B observations and M prediction identities: O(N+B+M) Java
        // transport writes/storage, O(1) call depth. All configurations/oracles/
        // ledgers/signals stay borrowed until the ONE native call returns. Immutable
        // records and copied lists are frozen before callbacks. This transport is
        // outside the native ledger; native capture coexistence is admitted there.
        // Search, geometry, callbacks, allocations and reclamation are separate.
        var rows = array(arena, members.size(), NativeAbi.StationaryCohortMember.SIZE);
        int cursor = 0;
        for (int i = 0; i < members.size(); ++i) {
            var member = members.get(i);
            var configuration = handles.get(cursor++);
            var terrain = handles.get(cursor++);
            var budget = member.routing().memoryBudget() == null ? MemorySegment.NULL : handles.get(cursor++);
            var routing = NativeIncremental.settings(arena, member.routing(), budget);
            writeMember(
                    arena,
                    rows.asSlice(
                            (long) i * NativeAbi.StationaryCohortMember.SIZE, NativeAbi.StationaryCohortMember.SIZE),
                    member,
                    configuration,
                    terrain,
                    routing,
                    controls.get(i + 1));
        }
        var bodies = array(arena, fixed.size(), NativeAbi.StationaryGroundBody.SIZE);
        for (int i = 0; i < fixed.size(); ++i)
            NativeStationaryGround.writeBody(
                    bodies.asSlice((long) i * NativeAbi.StationaryGroundBody.SIZE, NativeAbi.StationaryGroundBody.SIZE),
                    fixed.get(i));
        var permission = NativeStructures.structure(arena, NativeAbi.StationaryCohortGrant.SIZE);
        permission.set(JAVA_LONG, NativeAbi.StationaryCohortGrant.MAXIMUM_BODIES, grant.maximumBodies());
        permission.set(JAVA_LONG, NativeAbi.StationaryCohortGrant.MAXIMUM_ORDERS, grant.maximumOrders());
        permission.set(
                JAVA_LONG,
                NativeAbi.StationaryCohortGrant.MAXIMUM_CERTIFICATE_CHECKS,
                grant.maximumCertificateChecks());
        permission.set(JAVA_FLOAT, NativeAbi.StationaryCohortGrant.TRACKING_MARGIN, grant.trackingMargin());
        var forecast = NativeStructures.structure(arena, NativeAbi.MotionScheduleSettings.SIZE);
        NativeMotionSchedules.writeSettings(forecast, grant.forecast());
        permission.set(ADDRESS, NativeAbi.StationaryCohortGrant.FORECAST, forecast);
        return NativeHandles.adopt(
                runtime.stationaryGround()
                        .cohortPrepare(
                                rows,
                                members.size(),
                                NativeAbi.StationaryCohortMember.SIZE,
                                bodies,
                                fixed.size(),
                                NativeAbi.StationaryGroundBody.SIZE,
                                permission,
                                controls.getFirst(),
                                arena),
                handle -> new PreparedStationaryCohort(runtime, handle),
                runtime.stationaryGround()::cohortDestroy);
    }

    private static MemorySegment array(Arena arena, long count, long stride) {
        return count == 0
                ? MemorySegment.NULL
                : arena.allocate(Math.multiplyExact(count, stride), JAVA_LONG.byteAlignment());
    }

    private static void writeMember(
            Arena arena,
            MemorySegment row,
            StationaryCohortMember member,
            MemorySegment configuration,
            MemorySegment terrain,
            MemorySegment routing,
            MemorySegment control) {
        NativeStructures.initializeHeader(row, NativeAbi.StationaryCohortMember.SIZE);
        row.set(JAVA_LONG, NativeAbi.StationaryCohortMember.IDENTITY, member.identity());
        row.set(JAVA_LONG, NativeAbi.StationaryCohortMember.INTENTION_REVISION, member.intentionRevision());
        row.set(ADDRESS, NativeAbi.StationaryCohortMember.CONFIGURATION, configuration);
        row.set(ADDRESS, NativeAbi.StationaryCohortMember.TERRAIN, terrain);
        long stamp = NativeAbi.StationaryCohortMember.EXPECTED_SOURCE;
        row.set(
                JAVA_LONG,
                stamp + NativeAbi.CollisionStamp.DOMAIN,
                member.expectedSource().domain());
        row.set(
                JAVA_LONG,
                stamp + NativeAbi.CollisionStamp.SOURCE,
                member.expectedSource().source());
        row.set(
                JAVA_LONG,
                stamp + NativeAbi.CollisionStamp.REVISION,
                member.expectedSource().revision());
        var initial = row.asSlice(NativeAbi.StationaryCohortMember.INITIAL, NativeAbi.Size.MOVEMENT_STATE);
        NativeStructures.initializeHeader(initial, NativeAbi.Size.MOVEMENT_STATE);
        NativeControllerCodec.writeMovementState(initial, member.initial());
        NativeGeometry.writeVec3(row, NativeAbi.StationaryCohortMember.CENTER_OFFSET, member.centerOffset());
        NativeGeometry.writeVec3(row, NativeAbi.StationaryCohortMember.TARGET, member.target());
        row.set(JAVA_FLOAT, NativeAbi.StationaryCohortMember.BODY_RADIUS, member.bodyRadius());
        row.set(JAVA_FLOAT, NativeAbi.StationaryCohortMember.CLEARANCE_RADIUS, member.clearanceRadius());
        row.set(JAVA_FLOAT, NativeAbi.StationaryCohortMember.ARRIVAL_PRECISION, member.arrivalPrecision());
        row.set(
                JAVA_INT,
                NativeAbi.StationaryCohortMember.VISIBILITY_POLICY,
                member.visibility().ordinal());
        row.set(JAVA_LONG, NativeAbi.StationaryCohortMember.MAXIMUM_PAIR_CHECKS, member.maximumPairChecks());
        row.set(ADDRESS, NativeAbi.StationaryCohortMember.ROUTING, routing);
        var modes = member.modes();
        var identities = modes.isEmpty()
                ? MemorySegment.NULL
                : arena.allocate(
                        Math.multiplyExact((long) modes.size(), JAVA_INT.byteSize()), JAVA_INT.byteAlignment());
        for (int i = 0; i < modes.size(); ++i)
            identities.set(
                    JAVA_INT, (long) i * JAVA_INT.byteSize(), modes.get(i).nativeValue());
        row.set(ADDRESS, NativeAbi.StationaryCohortMember.MODES, identities);
        row.set(JAVA_LONG, NativeAbi.StationaryCohortMember.MODE_COUNT, modes.size());
        row.set(ADDRESS, NativeAbi.StationaryCohortMember.CONTROL, control);
    }

    public static StationaryCohortInfo info(NativeFunctions runtime, MemorySegment owner) {
        try (var arena = Arena.ofConfined()) {
            var row = NativeStructures.structure(arena, NativeAbi.StationaryCohortInfo.SIZE);
            runtime.stationaryGround().cohortInfo(owner, row);
            Optional<StationaryCohortGrant> grant = Optional.empty();
            if (row.get(JAVA_INT, NativeAbi.StationaryCohortInfo.HAS_GRANT) != 0)
                grant = Optional.of(new StationaryCohortGrant(
                        row.get(JAVA_LONG, NativeAbi.StationaryCohortInfo.MAXIMUM_BODIES),
                        row.get(JAVA_LONG, NativeAbi.StationaryCohortInfo.MAXIMUM_ORDERS),
                        row.get(JAVA_LONG, NativeAbi.StationaryCohortInfo.MAXIMUM_CERTIFICATE_CHECKS),
                        row.get(JAVA_FLOAT, NativeAbi.StationaryCohortInfo.TRACKING_MARGIN),
                        NativeMotionSchedules.readSettings(row.asSlice(
                                NativeAbi.StationaryCohortInfo.FORECAST, NativeAbi.MotionScheduleSettings.SIZE))));
            return new StationaryCohortInfo(
                    MovementPreparationStatus.fromNative(row.get(JAVA_INT, NativeAbi.StationaryCohortInfo.STATUS)),
                    row.get(JAVA_LONG, NativeAbi.StationaryCohortInfo.MEMBERS),
                    row.get(JAVA_LONG, NativeAbi.StationaryCohortInfo.ORDERS),
                    row.get(JAVA_LONG, NativeAbi.StationaryCohortInfo.CANDIDATES),
                    row.get(JAVA_LONG, NativeAbi.StationaryCohortInfo.CERTIFICATES),
                    row.get(JAVA_LONG, NativeAbi.StationaryCohortInfo.PHYSICAL_STEPS),
                    row.get(JAVA_LONG, NativeAbi.StationaryCohortInfo.CERTIFICATE_CHECKS),
                    row.get(JAVA_LONG, NativeAbi.StationaryCohortInfo.OBSERVED_ADMITTED_BYTES),
                    row.get(JAVA_DOUBLE, NativeAbi.StationaryCohortInfo.BEGIN_SECONDS),
                    row.get(JAVA_DOUBLE, NativeAbi.StationaryCohortInfo.END_SECONDS),
                    row.get(JAVA_INT, NativeAbi.StationaryCohortInfo.EXHAUSTED_ORDER_SPACE) != 0,
                    grant,
                    row.get(JAVA_INT, NativeAbi.StationaryCohortInfo.HAS_INITIAL_CONFLICT) == 0
                            ? Optional.empty()
                            : Optional.of(new StationaryCohortInitialConflict(
                                    row.get(JAVA_LONG, NativeAbi.StationaryCohortInfo.FIRST_INDEX),
                                    row.get(JAVA_LONG, NativeAbi.StationaryCohortInfo.SECOND_INDEX),
                                    row.get(JAVA_INT, NativeAbi.StationaryCohortInfo.FIRST_FIXED) != 0,
                                    row.get(JAVA_INT, NativeAbi.StationaryCohortInfo.SECOND_FIXED) != 0)));
        }
    }

    public static StationaryCohortReceipt member(NativeFunctions runtime, MemorySegment owner, long index) {
        try (var arena = Arena.ofConfined()) {
            var row = NativeStructures.structure(arena, NativeAbi.StationaryCohortReceipt.SIZE);
            runtime.stationaryGround().cohortMember(owner, index, row);
            var stamp =
                    row.asSlice(NativeAbi.StationaryCohortReceipt.SOURCE, NativeAbi.Size.TRAJECTORY_CONSTRAINT_STAMP);
            return new StationaryCohortReceipt(
                    row.get(JAVA_LONG, NativeAbi.StationaryCohortReceipt.IDENTITY),
                    row.get(JAVA_LONG, NativeAbi.StationaryCohortReceipt.INTENTION_REVISION),
                    NativeMotionSchedules.readState(
                            row.asSlice(NativeAbi.StationaryCohortReceipt.INITIAL, NativeAbi.Size.MOVEMENT_STATE)),
                    NativeGeometry.readVec3(row, NativeAbi.StationaryCohortReceipt.CENTER_OFFSET),
                    row.get(JAVA_FLOAT, NativeAbi.StationaryCohortReceipt.BODY_RADIUS),
                    new TrajectoryConstraintStamp(
                            stamp.get(JAVA_LONG, NativeAbi.CollisionStamp.DOMAIN),
                            stamp.get(JAVA_LONG, NativeAbi.CollisionStamp.SOURCE),
                            stamp.get(JAVA_LONG, NativeAbi.CollisionStamp.REVISION)),
                    row.get(JAVA_LONG, NativeAbi.StationaryCohortReceipt.PAIR_CHECKS),
                    row.get(JAVA_LONG, NativeAbi.StationaryCohortReceipt.EXPANDED_NODES));
        }
    }

    public static List<Long> order(NativeFunctions runtime, MemorySegment owner) {
        try (var arena = Arena.ofConfined()) {
            var count = arena.allocate(JAVA_LONG);
            runtime.stationaryGround().cohortOrder(owner, MemorySegment.NULL, 0, count);
            int size = Math.toIntExact(count.get(JAVA_LONG, 0));
            var values = array(arena, size, JAVA_LONG.byteSize());
            runtime.stationaryGround().cohortOrder(owner, values, size, count);
            var output = new ArrayList<Long>(size);
            for (int i = 0; i < size; ++i) output.add(values.get(JAVA_LONG, (long) i * JAVA_LONG.byteSize()));
            return List.copyOf(output);
        }
    }

    public static List<TimedPoint> points(NativeFunctions runtime, MemorySegment owner, long index) {
        try (var arena = Arena.ofConfined()) {
            var count = arena.allocate(JAVA_LONG);
            runtime.stationaryGround().cohortPoints(owner, index, MemorySegment.NULL, 0, count);
            long size = count.get(JAVA_LONG, 0);
            var values = array(arena, size, NativeAbi.TimedPoint.SIZE);
            runtime.stationaryGround().cohortPoints(owner, index, values, size, count);
            return List.copyOf(NativeTimedPoints.read(values, count.get(JAVA_LONG, 0)));
        }
    }

    public static PreparedMovement candidate(NativeFunctions runtime, MemorySegment owner, long index) {
        return NativeHandles.create(
                arena -> runtime.stationaryGround().cohortCandidate(owner, index, arena),
                handle -> new PreparedMovement(runtime, handle),
                runtime.movement()::movementPreparationDestroy);
    }

    public static MovementPreparationStatus sourceStatus(NativeFunctions runtime, MemorySegment owner) {
        return NativeTrajectoryConstraint.checked(() -> {
            try (var arena = Arena.ofConfined()) {
                var output = arena.allocate(JAVA_INT);
                runtime.stationaryGround().cohortSourceStatus(owner, output);
                return MovementPreparationStatus.fromNative(output.get(JAVA_INT, 0));
            }
        });
    }
}
