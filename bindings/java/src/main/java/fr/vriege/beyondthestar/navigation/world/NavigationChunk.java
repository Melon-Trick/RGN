package fr.vriege.beyondthestar.navigation.world;

import fr.vriege.beyondthestar.internal.NativeFunctions;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.MemorySegment;

/** Owned streamable group retaining its native Volume owners. */
@SuppressWarnings("exports")
public final class NavigationChunk extends NativeResource {
    /** Infrastructure constructor.
     * @param runtime native runtime
     * @param handle owned chunk
     * @hidden */
    public NavigationChunk(NativeFunctions runtime, MemorySegment handle) {
        super(runtime, handle);
    }

    @Override
    protected void destroy(MemorySegment current) {
        nativeFunctions().chunkDestroy(current);
    }
}
