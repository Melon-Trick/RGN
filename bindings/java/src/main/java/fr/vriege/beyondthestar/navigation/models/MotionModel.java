package fr.vriege.beyondthestar.navigation.models;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeHandles;
import fr.vriege.beyondthestar.internal.motion.model.NativeMotionDriver;
import fr.vriege.beyondthestar.internal.motion.model.NativeMotionMemory;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.function.Consumer;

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
                var s = NativeStructures.structure(arena, NativeAbi.MotionState.SIZE);
                var c = NativeStructures.structure(arena, NativeAbi.MotionControl.SIZE);
                var e = NativeStructures.structure(arena, NativeAbi.MotionEnvironment.SIZE);
                var output = NativeStructures.structure(arena, NativeAbi.MotionStep.SIZE);
                NativeMotionMemory.writeState(s, state);
                NativeMotionMemory.writeControl(c, control);
                NativeMotionMemory.writeEnvironment(e, environment);
                nativeFunctions().model().motionModelStep(model, s, c, e, deltaTime, output);
                return NativeMotionMemory.readStep(output);
            }
        });
    }

    /** Fits actuators and integrates one step with this stateless model.
     * @param state physical observation
     * @param previous previous controls
     * @param desiredVelocity controller target
     * @param deltaTime simulation step in seconds
     * @param environment world forces
     * @param config bounded search settings
     * @return physical prediction; no live body is moved
     */
    public MotionDriverResult drive(
            MotionState state,
            MotionControl previous,
            Vec3 desiredVelocity,
            float deltaTime,
            MotionEnvironment environment,
            MotionDriverConfig config) {
        return withBorrowedHandle(model -> NativeMotionDriver.drive(
                nativeFunctions(), model, state, previous, desiredVelocity, deltaTime, environment, config));
    }
    /** Configures a search for one step.
     * @param state physical observation
     * @param previous previous controls
     * @param desiredVelocity controller target
     * @param deltaTime simulation step
     * @param environment world forces
     * @param configure callback-local settings
     * @return physical prediction
     */
    public MotionDriverResult drive(
            MotionState state,
            MotionControl previous,
            Vec3 desiredVelocity,
            float deltaTime,
            MotionEnvironment environment,
            Consumer<MotionDriverSetup> configure) {
        return drive(state, previous, desiredVelocity, deltaTime, environment, MotionDriverConfig.configure(configure));
    }

    /** Returns the copied native diagnostic name.
     * @return model name
     */
    public String name() {
        return NativeHandles.name(handle(), nativeFunctions().model()::motionModelCopyName);
    }

    @Override
    protected void destroy(MemorySegment handle) {
        nativeFunctions().model().motionModelDestroy(handle);
    }
}
