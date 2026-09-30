package fr.vriege.beyondthestar.internal.calls.steering;

import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.bind;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.intCall;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofInt;
import static java.lang.foreign.ValueLayout.ADDRESS;

import fr.vriege.beyondthestar.internal.calls.runtime.NativeCallContext;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandle;

/** Typed steering ABI adapter; execution remains native. */
public final class NativeSteeringCalls {
    private final NativeCallContext context;
    private final MethodHandle steeringEvaluate;

    public NativeSteeringCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        steeringEvaluate = bind(linker, dispatch, NativeAbi.Api.STEERING_EVALUATE, ofInt(ADDRESS, ADDRESS, ADDRESS));
    }

    public void steeringEvaluate(MemorySegment observation, MemorySegment config, MemorySegment output) {
        this.context.check(intCall(steeringEvaluate, observation, config, output));
    }
}
