package fr.vriege.beyondthestar.internal.engine;

import static java.lang.foreign.ValueLayout.JAVA_INT;

import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import java.lang.foreign.MemorySegment;

/** Internal ABI codec owned by engine. */
public final class NativeEngineHandleCodec {
    static {
        NativeStructures.requireSupportedRuntime();
    }

    private NativeEngineHandleCodec() {}

    public static void writeEngineHandle(MemorySegment target, long offset, int index, int generation) {
        target.set(JAVA_INT, offset + NativeAbi.EngineHandle.INDEX, index);
        target.set(JAVA_INT, offset + NativeAbi.EngineHandle.GENERATION, generation);
    }
}
