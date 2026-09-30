package fr.vriege.beyondthestar.internal.motion.model;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeCallbackOwner;
import fr.vriege.beyondthestar.navigation.models.MotionStrategy;
import java.lang.foreign.Arena;
import java.lang.foreign.FunctionDescriptor;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandles;
import java.nio.charset.StandardCharsets;
import java.util.Objects;

/** Creates one retained model using the same process-lifetime callback owner as other host ports. */
public final class NativeMotionStrategy {
    private static final MemorySegment STEP = NativeCallbackOwner.stub(
            MethodHandles.lookup(),
            "step",
            int.class,
            FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS, ADDRESS, JAVA_FLOAT, ADDRESS),
            MemorySegment.class,
            MemorySegment.class,
            MemorySegment.class,
            MemorySegment.class,
            float.class,
            MemorySegment.class);

    private NativeMotionStrategy() {}

    public static MemorySegment create(NativeFunctions functions, String name, MotionStrategy strategy) {
        Objects.requireNonNull(strategy, "strategy");
        byte[] bytes = Objects.requireNonNull(name, "name").getBytes(StandardCharsets.UTF_8);
        try (var owner = new NativeCallbackOwner(strategy);
                Arena arena = Arena.ofConfined()) {
            var settings = NativeStructures.structure(arena, NativeAbi.MotionModelSettings.SIZE);
            var encoded = arena.allocate(Math.max(1, bytes.length));
            encoded.asSlice(0, bytes.length).copyFrom(MemorySegment.ofArray(bytes));
            settings.set(ADDRESS, NativeAbi.MotionModelSettings.NAME, encoded);
            settings.set(JAVA_LONG, NativeAbi.MotionModelSettings.NAME_SIZE, bytes.length);
            settings.set(ADDRESS, NativeAbi.MotionModelSettings.USER_DATA, owner.token());
            settings.set(ADDRESS, NativeAbi.MotionModelSettings.STEP, STEP);
            settings.set(ADDRESS, NativeAbi.MotionModelSettings.RETAIN, NativeCallbackOwner.RETAIN);
            settings.set(ADDRESS, NativeAbi.MotionModelSettings.RELEASE, NativeCallbackOwner.RELEASE);
            return functions.model().motionModelCustom(settings, arena);
        }
    }

    @SuppressWarnings("restricted")
    private static int step(
            MemorySegment token,
            MemorySegment state,
            MemorySegment control,
            MemorySegment environment,
            float seconds,
            MemorySegment output) {
        try {
            var callback = NativeCallbackOwner.callback(token, MotionStrategy.class);
            var result = callback.step(
                    NativeMotionMemory.readState(state.reinterpret(NativeAbi.MotionState.SIZE)),
                    NativeMotionMemory.readControl(control.reinterpret(NativeAbi.MotionControl.SIZE)),
                    NativeMotionMemory.readEnvironment(environment.reinterpret(NativeAbi.MotionEnvironment.SIZE)),
                    seconds);
            NativeMotionMemory.writeStep(output.reinterpret(NativeAbi.MotionStep.SIZE), Objects.requireNonNull(result));
            return 0;
        } catch (Throwable failure) {
            return NativeCallbackOwner.failed(token, failure);
        }
    }
}
