package fr.vriege.beyondthestar.internal.motion.trajectory;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeCallbackOwner;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.navigation.trajectory.SmoothingConfig;
import fr.vriege.beyondthestar.navigation.trajectory.SmoothingContext;
import fr.vriege.beyondthestar.navigation.trajectory.SmoothingMode;
import fr.vriege.beyondthestar.navigation.trajectory.SmoothingStrategy;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryConstraintStamp;
import java.lang.foreign.Arena;
import java.lang.foreign.FunctionDescriptor;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandles;
import java.util.ArrayList;
import java.util.function.Supplier;

/** Submission owner; native agents and trajectories retain callback state independently. */
public final class NativeSmoothingStrategy implements AutoCloseable {
    private static final MemorySegment PROPOSE = NativeCallbackOwner.stub(
            MethodHandles.lookup(),
            "propose",
            int.class,
            FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS),
            MemorySegment.class,
            MemorySegment.class,
            MemorySegment.class);
    private final NativeFunctions functions;
    private final NativeCallbackOwner owner;
    private MemorySegment handle = MemorySegment.NULL;
    private boolean closed;

    public NativeSmoothingStrategy(NativeFunctions functions, SmoothingConfig config) {
        this.functions = functions;
        var strategy = config == null ? null : config.strategy();
        owner = new NativeCallbackOwner(strategy);
        if (strategy == null) return;
        try (Arena arena = Arena.ofConfined()) {
            var settings = NativeStructures.structure(arena, NativeAbi.SmoothingStrategySettings.SIZE);
            settings.set(ADDRESS, NativeAbi.SmoothingStrategySettings.USER_DATA, owner.token());
            settings.set(ADDRESS, NativeAbi.SmoothingStrategySettings.PROPOSE, PROPOSE);
            settings.set(ADDRESS, NativeAbi.SmoothingStrategySettings.RETAIN, NativeCallbackOwner.RETAIN);
            settings.set(ADDRESS, NativeAbi.SmoothingStrategySettings.RELEASE, NativeCallbackOwner.RELEASE);
            handle = functions.trajectory().smoothingStrategyCreate(settings, arena);
        } catch (RuntimeException | Error failure) {
            owner.close();
            throw failure;
        }
    }

    public MemorySegment handle() {
        return handle;
    }

    public void attachController(MemorySegment settings) {
        settings.set(ADDRESS, NativeAbi.ControllerConfig.CUSTOM_SMOOTHING, handle);
    }

    public <T> T invoke(Supplier<T> call) {
        try {
            return call.get();
        } catch (RuntimeException | Error failure) {
            owner.rethrowFailure("custom smoothing strategy failed");
            throw failure;
        }
    }

    @Override
    public void close() {
        if (closed) return;
        closed = true;
        try {
            if (!handle.equals(MemorySegment.NULL)) functions.trajectory().smoothingStrategyDestroy(handle);
        } finally {
            owner.close();
        }
    }

    // Buffers are borrowed for this call only. Copy values before calling Java and never expose pointers.
    @SuppressWarnings("restricted")
    private static int propose(MemorySegment token, MemorySegment borrowed, MemorySegment output) {
        try {
            var c = borrowed.reinterpret(NativeAbi.SmoothingContext.SIZE);
            int count = Math.toIntExact(c.get(JAVA_LONG, NativeAbi.SmoothingContext.KNOT_COUNT));
            long bytes = Math.multiplyExact((long) count, NativeAbi.Size.VEC3);
            var source = c.get(ADDRESS, NativeAbi.SmoothingContext.SOURCE_KNOTS).reinterpret(bytes);
            var points = new ArrayList<Vec3>(count);
            for (int i = 0; i < count; ++i) points.add(NativeGeometry.readVec3(source, (long) i * NativeAbi.Size.VEC3));
            var s = c.asSlice(NativeAbi.SmoothingContext.SETTINGS, 24);
            var settings = new SmoothingConfig(
                    SmoothingMode.fromNative(s.get(JAVA_INT, NativeAbi.SmoothingConfig.MODE)),
                    s.get(JAVA_FLOAT, NativeAbi.SmoothingConfig.MAXIMUM_KNOT_OFFSET),
                    s.get(JAVA_FLOAT, NativeAbi.SmoothingConfig.PREFERRED_CLEARANCE),
                    s.get(JAVA_FLOAT, NativeAbi.SmoothingConfig.CURVATURE_WEIGHT),
                    s.get(JAVA_FLOAT, NativeAbi.SmoothingConfig.CLEARANCE_WEIGHT),
                    s.get(JAVA_INT, NativeAbi.SmoothingConfig.ITERATIONS));
            var context = new SmoothingContext(
                    points,
                    new TrajectoryConstraintStamp(
                            c.get(JAVA_LONG, NativeAbi.SmoothingContext.DOMAIN),
                            c.get(JAVA_LONG, NativeAbi.SmoothingContext.SOURCE),
                            c.get(JAVA_LONG, NativeAbi.SmoothingContext.REVISION)),
                    c.get(JAVA_FLOAT, NativeAbi.SmoothingContext.AGENT_RADIUS),
                    settings);
            var proposed =
                    NativeCallbackOwner.callback(token, SmoothingStrategy.class).propose(context);
            if (proposed == null || proposed.size() != count)
                throw new IllegalArgumentException("smoothing must preserve knot count");
            var target = output.reinterpret(bytes);
            for (int i = 0; i < count; ++i)
                NativeGeometry.writeVec3(target, (long) i * NativeAbi.Size.VEC3, proposed.get(i));
            return 0;
        } catch (Throwable failure) {
            return NativeCallbackOwner.failed(token, failure);
        }
    }
}
