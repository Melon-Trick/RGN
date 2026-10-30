package fr.vriege.rgn.internal.coordination.guidance;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.internal.calls.NativeFunctions;
import fr.vriege.rgn.internal.execution.NativeExecutionControl;
import fr.vriege.rgn.internal.framework.abi.NativeAbi;
import fr.vriege.rgn.internal.framework.memory.NativeStructures;
import fr.vriege.rgn.internal.geometry.NativeGeometry;
import fr.vriege.rgn.internal.motion.constraints.NativeTrajectoryConstraint;
import fr.vriege.rgn.internal.planning.incremental.NativeIncremental;
import fr.vriege.rgn.navigation.coordination.guidance.StationaryGroundBody;
import fr.vriege.rgn.navigation.coordination.guidance.StationaryGroundQuery;
import fr.vriege.rgn.navigation.coordination.guidance.StationaryGroundResult;
import fr.vriege.rgn.navigation.coordination.guidance.StationaryGroundWork;
import fr.vriege.rgn.navigation.query.PathResultStatus;
import fr.vriege.rgn.navigation.trajectory.TrajectoryConstraint;
import fr.vriege.rgn.runtime.ExecutionControl;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.Objects;

/** Synchronous borrowed marshalling using the shared terrain, routing and control adapters. */
public final class NativeStationaryGround {
    private NativeStationaryGround() {}

    public static StationaryGroundResult propose(
            NativeFunctions functions,
            StationaryGroundQuery query,
            TrajectoryConstraint terrain,
            StationaryGroundWork work,
            ExecutionControl control) {
        Objects.requireNonNull(query);
        Objects.requireNonNull(work);
        Objects.requireNonNull(terrain);
        Objects.requireNonNull(control);
        try (var arena = Arena.ofConfined()) {
            return NativeIncremental.settings(
                    functions,
                    arena,
                    query.routing(),
                    routing -> NativeExecutionControl.withControl(
                            functions,
                            control,
                            execution -> NativeTrajectoryConstraint.execute(
                                    functions,
                                    arena,
                                    terrain,
                                    oracle -> execute(functions, arena, query, work, routing, execution, oracle))));
        }
    }

    private static StationaryGroundResult execute(
            NativeFunctions functions,
            Arena arena,
            StationaryGroundQuery query,
            StationaryGroundWork work,
            MemorySegment routing,
            MemorySegment execution,
            MemorySegment oracle) {
        var input = NativeStructures.structure(arena, NativeAbi.StationaryGroundQuery.SIZE);
        var mover = NativeStructures.structure(arena, NativeAbi.StationaryGroundBody.SIZE);
        writeBody(mover, query.mover());
        input.set(ADDRESS, NativeAbi.StationaryGroundQuery.MOVER, mover);
        NativeGeometry.writeVec3(input, NativeAbi.StationaryGroundQuery.TARGET, query.target());
        input.set(JAVA_FLOAT, NativeAbi.StationaryGroundQuery.CLEARANCE_RADIUS, query.clearanceRadius());
        input.set(JAVA_FLOAT, NativeAbi.StationaryGroundQuery.SEED_DEVIATION, query.seedDeviation());
        input.set(JAVA_LONG, NativeAbi.StationaryGroundQuery.MAXIMUM_BODIES, query.maximumBodies());
        input.set(JAVA_LONG, NativeAbi.StationaryGroundQuery.MAXIMUM_PAIR_CHECKS, query.maximumPairChecks());
        input.set(
                JAVA_INT,
                NativeAbi.StationaryGroundQuery.VISIBILITY_POLICY,
                query.visibilityPolicy().ordinal());
        long stride = NativeAbi.StationaryGroundBody.SIZE;
        var bodies = query.obstacles().isEmpty()
                ? MemorySegment.NULL
                : arena.allocate(Math.multiplyExact((long) query.obstacles().size(), stride), JAVA_INT.byteAlignment());
        for (int i = 0; i < query.obstacles().size(); ++i)
            writeBody(bodies.asSlice(i * stride, stride), query.obstacles().get(i));
        var counts = NativeStructures.structure(arena, NativeAbi.StationaryGroundWork.SIZE);
        counts.set(JAVA_LONG, NativeAbi.StationaryGroundWork.BROAD_VISITS, work.broadVisits());
        counts.set(JAVA_LONG, NativeAbi.StationaryGroundWork.PAIR_CHECKS, work.pairChecks());
        counts.set(JAVA_LONG, NativeAbi.StationaryGroundWork.TERRAIN_CHECKS, work.terrainChecks());
        // Ask the native registry for its structural output bound, capped by the
        // user's node quota. O(B+K) transport storage and writes
        // for B observations/K output capacity, not allocation of the user's entire
        // maximumNodes quota. Native search/geometry and callback costs are separate;
        // Java transport is outside the native ledger and is not a process-RSS bound.
        var extent = arena.allocate(JAVA_LONG);
        long capacity = functions
                .stationaryGround()
                .capacity(query.obstacles().size(), query.routing().maximumNodes(), extent);
        var points = arena.allocate(Math.multiplyExact(capacity, NativeAbi.Size.VEC3), JAVA_FLOAT.byteAlignment());
        var info = NativeStructures.structure(arena, NativeAbi.StationaryGroundInfo.SIZE);
        functions
                .stationaryGround()
                .propose(
                        input,
                        bodies,
                        query.obstacles().size(),
                        stride,
                        oracle,
                        routing,
                        execution,
                        counts,
                        points,
                        capacity,
                        info);
        var status = PathResultStatus.values()[info.get(JAVA_INT, NativeAbi.StationaryGroundInfo.STATUS)];
        long written = info.get(JAVA_LONG, NativeAbi.StationaryGroundInfo.WRITTEN);
        if (written < 0 || written > capacity || (status != PathResultStatus.SUCCESS && written != 0))
            throw new IllegalStateException("native stationary guidance returned invalid output extent");
        var result = new ArrayList<Vec3>(Math.toIntExact(written));
        for (long i = 0; i < written; ++i) result.add(NativeGeometry.readVec3(points, i * NativeAbi.Size.VEC3));
        return new StationaryGroundResult(
                status,
                result,
                info.get(JAVA_LONG, NativeAbi.StationaryGroundInfo.EXPANDED_NODES),
                new StationaryGroundWork(
                        counts.get(JAVA_LONG, NativeAbi.StationaryGroundWork.BROAD_VISITS),
                        counts.get(JAVA_LONG, NativeAbi.StationaryGroundWork.PAIR_CHECKS),
                        counts.get(JAVA_LONG, NativeAbi.StationaryGroundWork.TERRAIN_CHECKS)));
    }

    /** Shared stationary observation transport; caller owns the record storage. */
    public static void writeBody(MemorySegment row, StationaryGroundBody value) {
        NativeStructures.initializeHeader(row, NativeAbi.StationaryGroundBody.SIZE);
        NativeGeometry.writeVec3(row, NativeAbi.StationaryGroundBody.POSITION, value.position());
        NativeGeometry.writeVec3(row, NativeAbi.StationaryGroundBody.VELOCITY, value.velocity());
        NativeGeometry.writeVec3(row, NativeAbi.StationaryGroundBody.ACCELERATION, value.acceleration());
        NativeGeometry.writeVec3(row, NativeAbi.StationaryGroundBody.CENTER_OFFSET, value.centerOffset());
        row.set(JAVA_FLOAT, NativeAbi.StationaryGroundBody.RADIUS, value.radius());
    }
}
