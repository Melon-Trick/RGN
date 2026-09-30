package fr.vriege.beyondthestar.runtime;

import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;

/** Shared native admission ledger. Retained storage keeps its ledger alive after this owner closes.
 * Tracks admitted owner/voxel storage, not total process memory or Volume publication scratch. */
@SuppressWarnings("exports")
public final class RetainedMemoryBudget extends NativeResource {
    /** Infrastructure owner.
     * @param runtime library
     * @param handle owned ledger
     * @hidden */
    public RetainedMemoryBudget(NativeFunctions runtime, MemorySegment handle) {
        super(runtime, handle);
    }
    /** Current admission counters.
     * @param maximumBytes capacity
     * @param usedBytes admitted live storage */
    public record Info(long maximumBytes, long usedBytes) {}
    /** Reads native counters.
     * @return counters */
    public Info info() {
        try (var arena = Arena.ofConfined()) {
            var out = NativeStructures.structure(arena, NativeAbi.RetainedBudgetInfo.SIZE);
            nativeFunctions().execution().retainedBudgetInfo(handle(), out);
            return new Info(
                    out.get(JAVA_LONG, NativeAbi.RetainedBudgetInfo.MAXIMUM_BYTES),
                    out.get(JAVA_LONG, NativeAbi.RetainedBudgetInfo.USED_BYTES));
        }
    }

    @Override
    protected void destroy(MemorySegment value) {
        nativeFunctions().execution().retainedBudgetDestroy(value);
    }
}
