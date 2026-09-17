package fr.vriege.beyondthestar.navigation.models;

import static java.lang.foreign.ValueLayout.JAVA_BYTE;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.NativeAbi;
import fr.vriege.beyondthestar.internal.NativeFunctions;
import fr.vriege.beyondthestar.internal.NativeMemory;
import fr.vriege.beyondthestar.internal.NativeMotionMemory;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.nio.charset.StandardCharsets;

/** Retained stateless dynamics. Host code still owns collision/contact and applies the returned state.
 * Do not race destruction against another operation. Independent retained handles may step concurrently. */
@SuppressWarnings("exports")
public final class MotionModel extends NativeResource {
    /** Infrastructure constructor.
     * @param functions ABI
     * @param handle owned model
     * @hidden */
    public MotionModel(NativeFunctions functions, MemorySegment handle) {
        super(functions, handle);
    }
    /** Integrates one valid step without changing the input.
     *
     * @param state current state
     * @param control actuators
     * @param environment world properties
     *
     * @param deltaTime positive seconds
     * @return complete native result
     */
    public MotionStep step(MotionState state, MotionControl control, MotionEnvironment environment, float deltaTime) {
        return withBorrowedHandle(model -> {
            try (Arena arena = Arena.ofConfined()) {
                var s = NativeMemory.structure(arena, NativeAbi.MotionState.SIZE);
                var c = NativeMemory.structure(arena, NativeAbi.MotionControl.SIZE);
                var e = NativeMemory.structure(arena, NativeAbi.MotionEnvironment.SIZE);
                var output = NativeMemory.structure(arena, NativeAbi.MotionStep.SIZE);
                NativeMotionMemory.writeState(s, state);
                NativeMotionMemory.writeControl(c, control);
                NativeMotionMemory.writeEnvironment(e, environment);
                nativeFunctions().motionModelStep(model, s, c, e, deltaTime, output);
                return NativeMotionMemory.readStep(output);
            }
        });
    }

    /** Returns the copied native diagnostic name.
     * @return model name
     */
    public String name() {
        try (Arena arena = Arena.ofConfined()) {
            var count = arena.allocate(JAVA_LONG);
            nativeFunctions().motionModelCopyName(handle(), MemorySegment.NULL, 0, count);
            long size = count.get(JAVA_LONG, 0);
            var data = arena.allocate(Math.max(1, size));
            nativeFunctions().motionModelCopyName(handle(), data, size, count);
            return new String(data.asSlice(0, size).toArray(JAVA_BYTE), StandardCharsets.UTF_8);
        }
    }

    @Override
    protected void destroy(MemorySegment handle) {
        nativeFunctions().motionModelDestroy(handle);
    }
}
