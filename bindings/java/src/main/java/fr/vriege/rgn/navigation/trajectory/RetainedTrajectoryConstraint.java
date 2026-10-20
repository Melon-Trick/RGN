package fr.vriege.rgn.navigation.trajectory;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.internal.calls.NativeFunctions;
import fr.vriege.rgn.internal.framework.abi.NativeAbi;
import fr.vriege.rgn.internal.motion.constraints.NativeTrajectoryConstraint;
import fr.vriege.rgn.internal.query.topology.NativeTopology;
import fr.vriege.rgn.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;

/** Immutable native oracle retained independently of provider, path and world owners. */
@SuppressWarnings("exports")
public final class RetainedTrajectoryConstraint extends NativeResource
        implements TrajectoryRoomPreference, ClassifiedTrajectoryConstraint {
    /** Infrastructure owner.
     * @param runtime library
     * @param handle owned oracle
     * @hidden */
    public RetainedTrajectoryConstraint(NativeFunctions runtime, MemorySegment handle) {
        super(runtime, handle);
    }

    @Override
    public TrajectoryConstraintStamp stamp() {
        return withBorrowedHandle(owner -> NativeTrajectoryConstraint.checked(() -> {
            try (var arena = Arena.ofConfined()) {
                var out = arena.allocate(NativeAbi.Size.TRAJECTORY_CONSTRAINT_STAMP, 8);
                nativeFunctions().constraints().constraintStamp(owner, out);
                return new TrajectoryConstraintStamp(
                        out.get(JAVA_LONG, NativeAbi.CollisionStamp.DOMAIN),
                        out.get(JAVA_LONG, NativeAbi.CollisionStamp.SOURCE),
                        out.get(JAVA_LONG, NativeAbi.CollisionStamp.REVISION));
            }
        }));
    }

    @Override
    public boolean contains(Vec3 point) {
        return withBorrowedHandle(owner -> NativeTrajectoryConstraint.checked(() -> {
            try (var arena = Arena.ofConfined()) {
                var out = arena.allocate(JAVA_INT);
                nativeFunctions().constraints().constraintContains(owner, NativeTopology.point(arena, point), out);
                return out.get(JAVA_INT, 0) != 0;
            }
        }));
    }

    @Override
    public boolean permitsSegment(Vec3 start, Vec3 end, float radius) {
        return withBorrowedHandle(owner -> NativeTrajectoryConstraint.checked(() -> {
            try (var arena = Arena.ofConfined()) {
                var out = arena.allocate(JAVA_INT);
                nativeFunctions()
                        .constraints()
                        .constraintPermitsSegment(
                                owner,
                                NativeTopology.point(arena, start),
                                NativeTopology.point(arena, end),
                                radius,
                                out);
                return out.get(JAVA_INT, 0) != 0;
            }
        }));
    }

    @Override
    public TrajectorySegmentStatus classifySegment(Vec3 start, Vec3 end, float radius) {
        return withBorrowedHandle(owner -> NativeTrajectoryConstraint.checked(() -> {
            try (var arena = Arena.ofConfined()) {
                var out = arena.allocate(JAVA_INT);
                nativeFunctions()
                        .constraints()
                        .constraintClassifySegment(
                                owner,
                                NativeTopology.point(arena, start),
                                NativeTopology.point(arena, end),
                                radius,
                                out);
                return TrajectorySegmentStatus.fromNative(out.get(JAVA_INT, 0));
            }
        }));
    }

    /** Reads the provider's soft clearance score; it is not a collision certificate.
     * @param point query point
     * @param radius body radius
     * @param horizon preferred additional room
     * @return native score */
    public float preferredRoom(Vec3 point, float radius, float horizon) {
        return withBorrowedHandle(owner -> NativeTrajectoryConstraint.checked(() -> {
            try (var arena = Arena.ofConfined()) {
                var out = arena.allocate(JAVA_FLOAT);
                nativeFunctions()
                        .constraints()
                        .constraintPreferredRoom(owner, NativeTopology.point(arena, point), radius, horizon, out);
                return out.get(JAVA_FLOAT, 0);
            }
        }));
    }

    @Override
    protected void destroy(MemorySegment value) {
        nativeFunctions().constraints().constraintDestroy(value);
    }
}
