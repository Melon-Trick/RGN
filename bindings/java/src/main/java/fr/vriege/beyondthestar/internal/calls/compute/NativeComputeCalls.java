package fr.vriege.beyondthestar.internal.calls.compute;

import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.bind;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.intCall;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofInt;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_INT;

import fr.vriege.beyondthestar.internal.calls.runtime.NativeCallContext;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandle;

/** Typed compute ABI adapter; execution remains native. */
public final class NativeComputeCalls {
    private final NativeCallContext context;
    private final MethodHandle computeCapabilities;

    public NativeComputeCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        computeCapabilities =
                bind(linker, dispatch, NativeAbi.Api.COMPUTE_CAPABILITIES, ofInt(JAVA_INT, JAVA_INT, ADDRESS));
    }

    public void computeCapabilities(int backend, int algorithm, MemorySegment output) {
        this.context.check(intCall(computeCapabilities, backend, algorithm, output));
    }
}
