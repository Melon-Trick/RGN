package fr.vriege.rgn.internal.calls.guidance;

import static fr.vriege.rgn.internal.framework.invocation.NativeDowncalls.bind;
import static fr.vriege.rgn.internal.framework.invocation.NativeDowncalls.intCall;
import static fr.vriege.rgn.internal.framework.invocation.NativeDowncalls.ofInt;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.rgn.internal.calls.runtime.NativeCallContext;
import fr.vriege.rgn.internal.framework.abi.NativeAbi;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandle;

/** Typed stateless proposal transport; all routing and separation stay native. */
public final class NativeStationaryGroundCalls {
    private final NativeCallContext context;
    private final MethodHandle propose;
    private final MethodHandle capacity;

    public NativeStationaryGroundCalls(NativeCallContext context) {
        this.context = context;
        capacity = bind(
                context.linker(),
                context.dispatch(),
                NativeAbi.Api.STATIONARY_GROUND_CAPACITY,
                ofInt(JAVA_LONG, JAVA_LONG, ADDRESS));
        propose = bind(
                context.linker(),
                context.dispatch(),
                NativeAbi.Api.STATIONARY_GROUND_PROPOSE,
                ofInt(
                        ADDRESS, ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS, JAVA_LONG,
                        ADDRESS));
    }

    public long capacity(long bodies, long maximumNodes, MemorySegment output) {
        context.check(intCall(capacity, bodies, maximumNodes, output));
        return output.get(JAVA_LONG, 0);
    }

    public void propose(
            MemorySegment query,
            MemorySegment obstacles,
            long count,
            long stride,
            MemorySegment terrain,
            MemorySegment routing,
            MemorySegment control,
            MemorySegment work,
            MemorySegment output,
            long capacity,
            MemorySegment info) {
        context.check(intCall(
                propose, query, obstacles, count, stride, terrain, routing, control, work, output, capacity, info));
    }
}
