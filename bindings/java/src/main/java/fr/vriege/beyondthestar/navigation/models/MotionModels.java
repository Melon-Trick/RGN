package fr.vriege.beyondthestar.navigation.models;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeHandles;
import fr.vriege.beyondthestar.internal.motion.model.NativeMotionMemory;
import fr.vriege.beyondthestar.internal.motion.model.NativeMotionStrategy;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Objects;
import java.util.function.Consumer;

/** Factories sharing native integration, validation and callback lifetimes. */
@SuppressWarnings("exports")
public final class MotionModels {
    private final NativeFunctions functions;
    /** Infrastructure constructor.
     * @param functions loaded ABI
     * @hidden */
    public MotionModels(NativeFunctions functions) {
        this.functions = functions;
    }

    static MotionModel wrap(NativeFunctions functions, MemorySegment handle) {
        return NativeHandles.adopt(
                handle, value -> new MotionModel(functions, value), functions.model()::motionModelDestroy);
    }
    /** Creates native default wheeled dynamics.
     * @return owned model */
    public MotionModel groundVehicle() {
        try (Arena arena = Arena.ofConfined()) {
            return wrap(functions, functions.model().motionModelGroundVehicle(MemorySegment.NULL, arena));
        }
    }
    /** Configures and creates wheeled dynamics.
     * @param configure local settings
     * @return owned model */
    public MotionModel groundVehicle(Consumer<GroundVehicleMotionSetup> configure) {
        var setup = new GroundVehicleMotionSetup();
        Objects.requireNonNull(configure).accept(setup);
        return groundVehicle(setup.snapshot());
    }
    /** Creates wheeled dynamics with all parameters.
     * @param config settings
     * @return owned model */
    public MotionModel groundVehicle(GroundVehicleMotionConfig config) {
        try (Arena arena = Arena.ofConfined()) {
            var settings = NativeStructures.structure(arena, NativeAbi.GroundVehicleMotionSettings.SIZE);
            NativeMotionMemory.writeGroundVehicleMotion(settings, config, arena);
            return wrap(functions, functions.model().motionModelGroundVehicle(settings, arena));
        }
    }
    /** Creates native default six-degree-of-freedom dynamics.
     * @return owned model */
    public MotionModel sixDof() {
        try (Arena arena = Arena.ofConfined()) {
            return wrap(functions, functions.model().motionModelSixDof(MemorySegment.NULL, arena));
        }
    }
    /** Configures and creates six-degree-of-freedom dynamics.
     * @param configure local settings
     * @return owned model */
    public MotionModel sixDof(Consumer<SixDofMotionSetup> configure) {
        var setup = new SixDofMotionSetup();
        Objects.requireNonNull(configure).accept(setup);
        return sixDof(setup.snapshot());
    }
    /** Creates six-degree-of-freedom dynamics with all parameters.
     * @param config settings
     * @return owned model */
    public MotionModel sixDof(SixDofMotionConfig config) {
        try (Arena arena = Arena.ofConfined()) {
            var settings = NativeStructures.structure(arena, NativeAbi.SixDofMotionSettings.SIZE);
            NativeMotionMemory.writeSixDofMotion(settings, config);
            return wrap(functions, functions.model().motionModelSixDof(settings, arena));
        }
    }
    /** Retains custom stateless dynamics.
     * @param name diagnostic name
     * @param strategy callback
     * @return owned model */
    public MotionModel custom(String name, MotionStrategy strategy) {
        return wrap(functions, NativeMotionStrategy.create(functions, name, strategy));
    }
    /** Creates an empty model registry.
     * @return owned registry */
    public MotionModelRegistry registry() {
        return NativeHandles.create(
                functions.model()::motionModelRegistryCreate,
                value -> new MotionModelRegistry(functions, value),
                functions.model()::motionModelRegistryDestroy);
    }
}
