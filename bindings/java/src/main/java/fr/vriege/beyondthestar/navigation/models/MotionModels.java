package fr.vriege.beyondthestar.navigation.models;

import fr.vriege.beyondthestar.internal.NativeAbi;
import fr.vriege.beyondthestar.internal.NativeFunctions;
import fr.vriege.beyondthestar.internal.NativeMemory;
import fr.vriege.beyondthestar.internal.NativeMotionMemory;
import fr.vriege.beyondthestar.internal.NativeMotionStrategy;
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
        try {
            return new MotionModel(functions, handle);
        } catch (RuntimeException | Error failure) {
            functions.motionModelDestroy(handle);
            throw failure;
        }
    }
    /** Creates native default wheeled dynamics.
     * @return owned model */
    public MotionModel groundVehicle() {
        try (Arena arena = Arena.ofConfined()) {
            return wrap(functions, functions.motionModelGroundVehicle(MemorySegment.NULL, arena));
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
            var settings = NativeMemory.structure(arena, NativeAbi.GroundVehicleMotionSettings.SIZE);
            NativeMotionMemory.writeGroundVehicleMotion(settings, config, arena);
            return wrap(functions, functions.motionModelGroundVehicle(settings, arena));
        }
    }
    /** Creates native default six-degree-of-freedom dynamics.
     * @return owned model */
    public MotionModel sixDof() {
        try (Arena arena = Arena.ofConfined()) {
            return wrap(functions, functions.motionModelSixDof(MemorySegment.NULL, arena));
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
            var settings = NativeMemory.structure(arena, NativeAbi.SixDofMotionSettings.SIZE);
            NativeMotionMemory.writeSixDofMotion(settings, config);
            return wrap(functions, functions.motionModelSixDof(settings, arena));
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
        try (Arena arena = Arena.ofConfined()) {
            var handle = functions.motionModelRegistryCreate(arena);
            try {
                return new MotionModelRegistry(functions, handle);
            } catch (RuntimeException | Error failure) {
                functions.motionModelRegistryDestroy(handle);
                throw failure;
            }
        }
    }
}
