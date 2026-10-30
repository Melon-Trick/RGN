package fr.vriege.rgn.internal.execution;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;

import fr.vriege.rgn.internal.calls.NativeFunctions;
import fr.vriege.rgn.internal.framework.abi.NativeAbi;
import fr.vriege.rgn.internal.framework.memory.NativeStructures;
import fr.vriege.rgn.runtime.ExecutionControl;
import fr.vriege.rgn.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.List;
import java.util.function.Function;

/** Shared control transport; deadlines and cancellation are enforced by the native operation. */
public final class NativeExecutionControl {
    private NativeExecutionControl() {}

    public static <T> T withControl(
            NativeFunctions functions, ExecutionControl control, Function<MemorySegment, T> operation) {
        // One fixed ABI control and at most two resource handles: O(1) local time
        // and transport storage. Preserve the existing single-control path rather
        // than adding group input/output lists to every ordinary call. The shared
        // codec below keeps identical fields and borrow lifetimes in both paths.
        // Native work, callbacks, allocation/reclamation and user operation costs
        // remain separate. This avoids added wrappers, not an asymptotic/CPU gain.
        var owners = new ArrayList<NativeResource>();
        if (control.memoryBudget() != null) owners.add(control.memoryBudget());
        if (control.cancellation() != null) owners.add(control.cancellation());
        return NativeResource.borrowAll(functions, owners, handles -> {
            try (var arena = Arena.ofConfined()) {
                int index = 0;
                var budget = control.memoryBudget() == null ? MemorySegment.NULL : handles.get(index++);
                var cancellation = control.cancellation() == null ? MemorySegment.NULL : handles.get(index);
                return operation.apply(write(arena, control, budget, cancellation));
            }
        });
    }

    private static MemorySegment write(
            Arena arena, ExecutionControl control, MemorySegment budget, MemorySegment cancellation) {
        var out = NativeStructures.structure(arena, NativeAbi.ExecutionControl.SIZE);
        out.set(ADDRESS, NativeAbi.ExecutionControl.MEMORY_BUDGET, budget);
        out.set(ADDRESS, NativeAbi.ExecutionControl.CANCELLATION, cancellation);
        out.set(JAVA_DOUBLE, NativeAbi.ExecutionControl.MAXIMUM_SECONDS, control.maximumSeconds());
        return out;
    }

    /** Borrows a whole control group without recursive Java frames or locks across native callbacks. */
    public static <T> T withControls(
            NativeFunctions functions, List<ExecutionControl> requested, Function<List<MemorySegment>, T> operation) {
        var controls = List.copyOf(requested);
        var owners = new ArrayList<NativeResource>();
        for (var control : controls) {
            if (control.memoryBudget() != null) owners.add(control.memoryBudget());
            if (control.cancellation() != null) owners.add(control.cancellation());
        }
        return NativeResource.borrowAll(functions, owners, handles -> {
            try (var arena = Arena.ofConfined()) {
                int index = 0;
                var rows = new ArrayList<MemorySegment>(controls.size());
                for (var control : controls) {
                    var budget = control.memoryBudget() == null ? MemorySegment.NULL : handles.get(index++);
                    var cancellation = control.cancellation() == null ? MemorySegment.NULL : handles.get(index++);
                    rows.add(write(arena, control, budget, cancellation));
                }
                // C controls + H resource handles: O(C+H) Java transport time/storage,
                // O(1) call depth. Every resource stays borrowed until the single native
                // operation completes; duplicates preserve their ordinary borrow counts.
                // Native deadline/cancellation work, callbacks, allocation/reclamation and
                // process memory are separate. No CPU improvement is claimed.
                return operation.apply(List.copyOf(rows));
            }
        });
    }
}
