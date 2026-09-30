package fr.vriege.beyondthestar.internal.motion.action;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeCallbackOwner;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeHandles;
import fr.vriege.beyondthestar.internal.motion.control.NativeControllerCodec;
import fr.vriege.beyondthestar.navigation.trajectory.ActionTrajectory;
import fr.vriege.beyondthestar.navigation.trajectory.ActionTrajectoryStrategy;
import java.lang.foreign.Arena;
import java.lang.foreign.FunctionDescriptor;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandles;
import java.util.Objects;

/** Uses the shared callback ownership/exception bridge, without an independent callback registry. */
public final class NativeActionTrajectoryStrategy {
    private NativeActionTrajectoryStrategy() {}

    private static final MemorySegment SAMPLE = NativeCallbackOwner.stub(
            MethodHandles.lookup(),
            "sample",
            int.class,
            FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_FLOAT, ADDRESS),
            MemorySegment.class,
            float.class,
            MemorySegment.class);

    public static ActionTrajectory create(
            NativeFunctions functions, float duration, ActionTrajectoryStrategy strategy) {
        try (var owner = new NativeCallbackOwner(Objects.requireNonNull(strategy));
                var arena = Arena.ofConfined()) {
            var callbacks = NativeStructures.structure(arena, NativeAbi.ActionTrajectoryCallbacks.SIZE);
            callbacks.set(JAVA_FLOAT, NativeAbi.ActionTrajectoryCallbacks.DURATION, duration);
            callbacks.set(ADDRESS, NativeAbi.ActionTrajectoryCallbacks.USER_DATA, owner.token());
            callbacks.set(ADDRESS, NativeAbi.ActionTrajectoryCallbacks.SAMPLE, SAMPLE);
            callbacks.set(ADDRESS, NativeAbi.ActionTrajectoryCallbacks.RETAIN, NativeCallbackOwner.RETAIN);
            callbacks.set(ADDRESS, NativeAbi.ActionTrajectoryCallbacks.RELEASE, NativeCallbackOwner.RELEASE);
            var output = arena.allocate(ADDRESS);
            functions.actions().actionTrajectoryCustom(callbacks, output);
            return NativeHandles.adopt(
                    output.get(ADDRESS, 0),
                    h -> new ActionTrajectory(functions, h, duration),
                    functions.actions()::actionTrajectoryDestroy);
        }
    }

    @SuppressWarnings("restricted")
    private static int sample(MemorySegment token, float seconds, MemorySegment output) {
        try {
            var value = NativeCallbackOwner.callback(token, ActionTrajectoryStrategy.class)
                    .sample(seconds);
            NativeControllerCodec.writeMovementState(
                    output.reinterpret(NativeAbi.Size.MOVEMENT_STATE), Objects.requireNonNull(value));
            return 0;
        } catch (Throwable failure) {
            return NativeCallbackOwner.failed(token, failure);
        }
    }
}
