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
import java.util.function.Function;

/** Shared control transport; deadlines and cancellation are enforced by the native operation. */
public final class NativeExecutionControl {
    private NativeExecutionControl() {}

    public static <T> T withControl(
            NativeFunctions functions, ExecutionControl control, Function<MemorySegment, T> operation) {
        var owners = new ArrayList<NativeResource>();
        if (control.memoryBudget() != null) owners.add(control.memoryBudget());
        if (control.cancellation() != null) owners.add(control.cancellation());
        return NativeResource.borrowAll(functions, owners, handles -> {
            try (var arena = Arena.ofConfined()) {
                var out = NativeStructures.structure(arena, NativeAbi.ExecutionControl.SIZE);
                int index = 0;
                if (control.memoryBudget() != null)
                    out.set(ADDRESS, NativeAbi.ExecutionControl.MEMORY_BUDGET, handles.get(index++));
                if (control.cancellation() != null)
                    out.set(ADDRESS, NativeAbi.ExecutionControl.CANCELLATION, handles.get(index));
                out.set(JAVA_DOUBLE, NativeAbi.ExecutionControl.MAXIMUM_SECONDS, control.maximumSeconds());
                return operation.apply(out);
            }
        });
    }
}
