package fr.vriege.beyondthestar.internal.world.streaming;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeCallbackOwner;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.navigation.world.ChunkLoadRequest;
import fr.vriege.beyondthestar.navigation.world.ChunkLoader;
import java.lang.foreign.Arena;
import java.lang.foreign.FunctionDescriptor;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandles;
import java.util.Objects;

/** Retained callback adapter; lifecycle protocol is shared with providers/planners/observers. */
public final class NativeChunkLoader {
    private NativeChunkLoader() {}

    private record Binding(NativeFunctions runtime, ChunkLoader loader) {}

    private static final MemorySegment LOAD = NativeCallbackOwner.stub(
            MethodHandles.lookup(),
            "load",
            int.class,
            FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS),
            MemorySegment.class,
            MemorySegment.class);

    public static void register(
            NativeFunctions runtime, MemorySegment stream, long id, Bounds3 bounds, long bytes, ChunkLoader loader) {
        try (var owner = new NativeCallbackOwner(new Binding(runtime, Objects.requireNonNull(loader)));
                var arena = Arena.ofConfined()) {
            var settings = NativeStructures.structure(arena, NativeAbi.ChunkLoaderSettings.SIZE);
            settings.set(JAVA_LONG, NativeAbi.ChunkLoaderSettings.ID, id);
            NativeGeometry.writeBounds(settings, NativeAbi.ChunkLoaderSettings.BOUNDS, Objects.requireNonNull(bounds));
            settings.set(JAVA_LONG, NativeAbi.ChunkLoaderSettings.ESTIMATED_BYTES, bytes);
            settings.set(ADDRESS, NativeAbi.ChunkLoaderSettings.USER_DATA, owner.token());
            settings.set(ADDRESS, NativeAbi.ChunkLoaderSettings.LOAD, LOAD);
            settings.set(ADDRESS, NativeAbi.ChunkLoaderSettings.RETAIN, NativeCallbackOwner.RETAIN);
            settings.set(ADDRESS, NativeAbi.ChunkLoaderSettings.RELEASE, NativeCallbackOwner.RELEASE);
            runtime.streaming().streamingRegisterChunk(stream, settings);
        }
    }

    private static int load(MemorySegment token, MemorySegment request) {
        try {
            var binding = NativeCallbackOwner.callback(token, Binding.class);
            try (var invocation = new ChunkLoadRequest(binding.runtime(), request)) {
                binding.loader().load(invocation);
            }
            return 0;
        } catch (Throwable failure) {
            return NativeCallbackOwner.failed(token, failure);
        }
    }
}
