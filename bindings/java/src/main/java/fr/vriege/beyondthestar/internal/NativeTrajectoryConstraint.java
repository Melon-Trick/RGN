package fr.vriege.beyondthestar.internal;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.navigation.trajectory.RetainedTrajectoryConstraint;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryConstraint;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryConstraintStamp;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.lang.foreign.Arena;
import java.lang.foreign.FunctionDescriptor;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandles;
import java.util.Objects;
import java.util.function.Function;

/** Synchronous ABI adapter; all upcalls expire with the caller's confined arena.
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
            return nativeConstraint.borrow(runtime, owner -> {
                var view = NativeMemory.structure(arena, NativeAbi.Size.TRAJECTORY_CONSTRAINT);
                runtime.constraintCallbacks(owner, view);
                return operation.apply(view);
            });
        }
        var callbacks = new NativeTrajectoryConstraint(arena, constraint);
        try {
            return operation.apply(callbacks.descriptor());
        } finally {
            callbacks.rethrowFailure();
        }
    }

    private final TrajectoryConstraint constraint;
    private final MemorySegment descriptor;
    private Throwable failure;

    public NativeTrajectoryConstraint(Arena arena, TrajectoryConstraint constraint) {
        this.constraint = Objects.requireNonNull(constraint, "constraint");
        descriptor = NativeMemory.structure(arena, NativeAbi.Size.TRAJECTORY_CONSTRAINT);
        bind(arena, NativeAbi.Collision.STAMP, "stamp", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS));
        bind(
                arena,
                NativeAbi.Collision.CONTAINS,
                "contains",
                FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS));
        bind(
                arena,
                NativeAbi.Collision.PERMITS_SEGMENT,
                "permitsSegment",
                FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS, JAVA_FLOAT, ADDRESS));
    }

    private void bind(Arena arena, long offset, String method, FunctionDescriptor signature) {
        try {
            var target = MethodHandles.lookup()
                    .findVirtual(getClass(), method, signature.toMethodType())
                    .bindTo(this);
            descriptor.set(ADDRESS, offset, Linker.nativeLinker().upcallStub(target, signature, arena));
        } catch (ReflectiveOperationException exception) {
            throw new ExceptionInInitializerError(exception);
        }
    }

    public MemorySegment descriptor() {
        return descriptor;
    }

    /** Restores the original Java failure only after control has safely returned from native. */
    public void rethrowFailure() {
        if (failure instanceof RuntimeException exception) throw exception;
        if (failure instanceof Error error) throw error;
        if (failure != null) throw new IllegalStateException("collision callback failed", failure);
    }

    private int failed(Throwable exception) {
        if (failure == null) failure = exception;
        return NativeStatus.INTERNAL_ERROR.nativeValue();
    }

    private int stamp(MemorySegment unused, MemorySegment output) {
        try {
            TrajectoryConstraintStamp value = Objects.requireNonNull(constraint.stamp(), "collision stamp");
            MemorySegment target = output.reinterpret(NativeAbi.Size.TRAJECTORY_CONSTRAINT_STAMP);
            target.set(JAVA_LONG, NativeAbi.CollisionStamp.DOMAIN, value.domain());
            target.set(JAVA_LONG, NativeAbi.CollisionStamp.SOURCE, value.source());
            target.set(JAVA_LONG, NativeAbi.CollisionStamp.REVISION, value.revision());
            return NativeStatus.SUCCESS.nativeValue();
        } catch (Throwable exception) {
            return failed(exception);
        }
    }

    private int contains(MemorySegment unused, MemorySegment point, MemorySegment output) {
        try {
            boolean allowed = constraint.contains(NativeMemory.readVec3(point.reinterpret(NativeAbi.Size.VEC3), 0));
            output.reinterpret(JAVA_INT.byteSize()).set(JAVA_INT, 0, allowed ? 1 : 0);
            return NativeStatus.SUCCESS.nativeValue();
        } catch (Throwable exception) {
            return failed(exception);
        }
    }

    private int permitsSegment(
            MemorySegment unused, MemorySegment start, MemorySegment end, float radius, MemorySegment output) {
        try {
            boolean allowed = constraint.permitsSegment(
                    NativeMemory.readVec3(start.reinterpret(NativeAbi.Size.VEC3), 0),
                    NativeMemory.readVec3(end.reinterpret(NativeAbi.Size.VEC3), 0),
                    radius);
            output.reinterpret(JAVA_INT.byteSize()).set(JAVA_INT, 0, allowed ? 1 : 0);
            return NativeStatus.SUCCESS.nativeValue();
        } catch (Throwable exception) {
            return failed(exception);
        }
    }
}
