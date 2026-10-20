package fr.vriege.rgn.internal.motion.constraints;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.rgn.internal.calls.NativeFunctions;
import fr.vriege.rgn.internal.framework.abi.NativeAbi;
import fr.vriege.rgn.internal.framework.memory.NativeStructures;
import fr.vriege.rgn.internal.framework.ownership.NativeCallbackOwner;
import fr.vriege.rgn.internal.geometry.NativeGeometry;
import fr.vriege.rgn.navigation.trajectory.ClassifiedTrajectoryConstraint;
import fr.vriege.rgn.navigation.trajectory.RetainedTrajectoryConstraint;
import fr.vriege.rgn.navigation.trajectory.TrajectoryConstraint;
import fr.vriege.rgn.navigation.trajectory.TrajectoryConstraintStamp;
import fr.vriege.rgn.navigation.trajectory.TrajectoryRoomPreference;
import fr.vriege.rgn.runtime.NativeStatus;
import java.lang.foreign.Arena;
import java.lang.foreign.FunctionDescriptor;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandles;
import java.util.Objects;
import java.util.function.Function;
import java.util.function.Supplier;

/** Shared borrowed/retained ABI adapter with process-lifetime callback stubs.
 * Restricted FFM access is confined here: native supplies stack pointers of compiler-verified
 * ABI sizes, copied immediately into Java values. No borrowed pointer escapes a callback.
 */
@SuppressWarnings("restricted")
public final class NativeTrajectoryConstraint {
    /** Uses a borrowed native descriptor directly for native oracles; host oracles use scoped upcalls. */
    public static <T> T execute(
            NativeFunctions runtime,
            Arena arena,
            TrajectoryConstraint constraint,
            Function<MemorySegment, T> operation) {
        if (constraint instanceof RetainedTrajectoryConstraint nativeConstraint) {
            return checked(() -> nativeConstraint.borrow(runtime, owner -> {
                var view = NativeStructures.structure(arena, NativeAbi.Size.TRAJECTORY_CONSTRAINT);
                runtime.constraints().constraintCallbacks(owner, view);
                return operation.apply(view);
            }));
        }
        try (var owner = new NativeCallbackOwner(Objects.requireNonNull(constraint))) {
            try {
                return operation.apply(descriptor(arena, owner, constraint));
            } finally {
                owner.rethrowOriginalFailure();
            }
        }
    }

    private static final MemorySegment STAMP = NativeCallbackOwner.stub(
            MethodHandles.lookup(),
            "stamp",
            int.class,
            FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS),
            MemorySegment.class,
            MemorySegment.class);
    private static final MemorySegment CONTAINS = NativeCallbackOwner.stub(
            MethodHandles.lookup(),
            "contains",
            int.class,
            FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS),
            MemorySegment.class,
            MemorySegment.class,
            MemorySegment.class);
    private static final MemorySegment SEGMENT = NativeCallbackOwner.stub(
            MethodHandles.lookup(),
            "permitsSegment",
            int.class,
            FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS, JAVA_FLOAT, ADDRESS),
            MemorySegment.class,
            MemorySegment.class,
            MemorySegment.class,
            float.class,
            MemorySegment.class);
    private static final MemorySegment CLASSIFIED_SEGMENT = NativeCallbackOwner.stub(
            MethodHandles.lookup(),
            "classifySegment",
            int.class,
            FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS, JAVA_FLOAT, ADDRESS),
            MemorySegment.class,
            MemorySegment.class,
            MemorySegment.class,
            float.class,
            MemorySegment.class);
    private static final MemorySegment ROOM = NativeCallbackOwner.stub(
            MethodHandles.lookup(),
            "preferredRoom",
            int.class,
            FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_FLOAT, JAVA_FLOAT, ADDRESS),
            MemorySegment.class,
            MemorySegment.class,
            float.class,
            float.class,
            MemorySegment.class);

    private NativeTrajectoryConstraint() {}

    private static MemorySegment descriptor(Arena arena, NativeCallbackOwner owner, TrajectoryConstraint constraint) {
        var descriptor = NativeStructures.structure(arena, NativeAbi.Size.TRAJECTORY_CONSTRAINT);
        descriptor.set(ADDRESS, NativeAbi.Collision.USER_DATA, owner.token());
        descriptor.set(ADDRESS, NativeAbi.Collision.STAMP, STAMP);
        descriptor.set(ADDRESS, NativeAbi.Collision.CONTAINS, CONTAINS);
        descriptor.set(ADDRESS, NativeAbi.Collision.PERMITS_SEGMENT, SEGMENT);
        if (constraint instanceof ClassifiedTrajectoryConstraint)
            descriptor.set(ADDRESS, NativeAbi.Collision.CLASSIFY_SEGMENT, CLASSIFIED_SEGMENT);
        if (constraint instanceof TrajectoryRoomPreference)
            descriptor.set(ADDRESS, NativeAbi.Collision.PREFERRED_ROOM, ROOM);
        return descriptor;
    }

    public static MemorySegment retain(NativeFunctions runtime, TrajectoryConstraint constraint, Arena arena) {
        if (constraint instanceof RetainedTrajectoryConstraint nativeConstraint)
            return nativeConstraint.borrow(
                    runtime, value -> runtime.constraints().constraintRetain(value, arena));
        try (var owner = new NativeCallbackOwner(Objects.requireNonNull(constraint))) {
            var settings = NativeStructures.structure(arena, NativeAbi.RetainedConstraintSettings.SIZE);
            settings.set(ADDRESS, NativeAbi.RetainedConstraintSettings.CALLBACKS, descriptor(arena, owner, constraint));
            settings.set(ADDRESS, NativeAbi.RetainedConstraintSettings.USER_DATA, owner.token());
            settings.set(ADDRESS, NativeAbi.RetainedConstraintSettings.RETAIN, NativeCallbackOwner.RETAIN);
            settings.set(ADDRESS, NativeAbi.RetainedConstraintSettings.RELEASE, NativeCallbackOwner.RELEASE);
            return runtime.constraints().constraintCreate(settings, arena);
        }
    }

    public static <T> T call(Supplier<T> operation) {
        return NativeCallbackOwner.invoke(operation);
    }

    public static <T> T checked(Supplier<T> operation) {
        return NativeCallbackOwner.invokeChecked(operation);
    }

    private static int stamp(MemorySegment token, MemorySegment output) {
        try {
            TrajectoryConstraintStamp value = Objects.requireNonNull(
                    NativeCallbackOwner.callback(token, TrajectoryConstraint.class)
                            .stamp(),
                    "collision stamp");
            MemorySegment target = output.reinterpret(NativeAbi.Size.TRAJECTORY_CONSTRAINT_STAMP);
            target.set(JAVA_LONG, NativeAbi.CollisionStamp.DOMAIN, value.domain());
            target.set(JAVA_LONG, NativeAbi.CollisionStamp.SOURCE, value.source());
            target.set(JAVA_LONG, NativeAbi.CollisionStamp.REVISION, value.revision());
            return NativeStatus.SUCCESS.nativeValue();
        } catch (Throwable exception) {
            return NativeCallbackOwner.failed(token, exception);
        }
    }

    private static int contains(MemorySegment token, MemorySegment point, MemorySegment output) {
        try {
            boolean allowed = NativeCallbackOwner.callback(token, TrajectoryConstraint.class)
                    .contains(NativeGeometry.readVec3(point.reinterpret(NativeAbi.Size.VEC3), 0));
            output.reinterpret(JAVA_INT.byteSize()).set(JAVA_INT, 0, allowed ? 1 : 0);
            return NativeStatus.SUCCESS.nativeValue();
        } catch (Throwable exception) {
            return NativeCallbackOwner.failed(token, exception);
        }
    }

    private static int permitsSegment(
            MemorySegment token, MemorySegment start, MemorySegment end, float radius, MemorySegment output) {
        try {
            boolean allowed = NativeCallbackOwner.callback(token, TrajectoryConstraint.class)
                    .permitsSegment(
                            NativeGeometry.readVec3(start.reinterpret(NativeAbi.Size.VEC3), 0),
                            NativeGeometry.readVec3(end.reinterpret(NativeAbi.Size.VEC3), 0),
                            radius);
            output.reinterpret(JAVA_INT.byteSize()).set(JAVA_INT, 0, allowed ? 1 : 0);
            return NativeStatus.SUCCESS.nativeValue();
        } catch (Throwable exception) {
            return NativeCallbackOwner.failed(token, exception);
        }
    }

    private static int classifySegment(
            MemorySegment token, MemorySegment start, MemorySegment end, float radius, MemorySegment output) {
        try {
            var status =
                    Objects.requireNonNull(NativeCallbackOwner.callback(token, ClassifiedTrajectoryConstraint.class)
                            .classifySegment(
                                    NativeGeometry.readVec3(start.reinterpret(NativeAbi.Size.VEC3), 0),
                                    NativeGeometry.readVec3(end.reinterpret(NativeAbi.Size.VEC3), 0),
                                    radius));
            output.reinterpret(JAVA_INT.byteSize()).set(JAVA_INT, 0, status.nativeValue());
            return NativeStatus.SUCCESS.nativeValue();
        } catch (Throwable failure) {
            return NativeCallbackOwner.failed(token, failure);
        }
    }

    private static int preferredRoom(
            MemorySegment token, MemorySegment point, float radius, float horizon, MemorySegment output) {
        try {
            float room = NativeCallbackOwner.callback(token, TrajectoryRoomPreference.class)
                    .preferredRoom(NativeGeometry.readVec3(point.reinterpret(NativeAbi.Size.VEC3), 0), radius, horizon);
            output.reinterpret(Float.BYTES).set(JAVA_FLOAT, 0, room);
            return 0;
        } catch (Throwable failure) {
            return NativeCallbackOwner.failed(token, failure);
        }
    }
}
