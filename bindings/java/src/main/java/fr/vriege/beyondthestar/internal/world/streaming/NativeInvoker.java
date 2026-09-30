package fr.vriege.beyondthestar.internal.world.streaming;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.function.BiFunction;

/** Shared invoker layout for Volume and Surface runtimes. */
public final class NativeInvoker {
    private NativeInvoker() {}

    public static <T> T invoke(
            long id, Vec3 position, float load, float unload, BiFunction<MemorySegment, Arena, T> operation) {
        try (var arena = Arena.ofConfined()) {
            return operation.apply(invoker(arena, id, position, load, unload), arena);
        }
    }

    private static MemorySegment invoker(Arena arena, long id, Vec3 position, float load, float unload) {
        var result = arena.allocate(NativeAbi.StreamingInvoker.SIZE, 8);
        result.set(JAVA_LONG, NativeAbi.StreamingInvoker.ID, id);
        NativeGeometry.writeVec3(result, NativeAbi.StreamingInvoker.POSITION, position);
        result.set(JAVA_FLOAT, NativeAbi.StreamingInvoker.LOAD_RADIUS, load);
        result.set(JAVA_FLOAT, NativeAbi.StreamingInvoker.UNLOAD_RADIUS, unload);
        return result;
    }
}
