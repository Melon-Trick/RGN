package fr.vriege.beyondthestar.internal.framework.memory;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_INT;

import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;

/** Internal ABI codec owned by memory. */
public final class NativeStructures {
    static {
        NativeStructures.requireSupportedRuntime();
    }

    private NativeStructures() {}

    public static final int HEADER_VERSION = 1;

    public static void requireSupportedRuntime() {
        if (ADDRESS.byteSize() != NativeAbi.POINTER_SIZE) {
            throw new UnsupportedOperationException("BeyondTheStars Java binding requires a 64-bit runtime");
        }
    }

    public static MemorySegment structure(Arena arena, int size) {
        MemorySegment result = arena.allocate(size, 8);
        initializeHeader(result, size);
        return result;
    }

    public static void initializeHeader(MemorySegment target, int size) {
        target.set(JAVA_INT, NativeAbi.StructureHeader.SIZE, size);
        target.set(JAVA_INT, NativeAbi.StructureHeader.VERSION, HEADER_VERSION);
    }
}
