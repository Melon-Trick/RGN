package fr.vriege.rgn.internal.calls.arrival;

import static fr.vriege.rgn.internal.framework.invocation.NativeDowncalls.bind;
import static fr.vriege.rgn.internal.framework.invocation.NativeDowncalls.intCall;
import static fr.vriege.rgn.internal.framework.invocation.NativeDowncalls.ofInt;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.rgn.internal.calls.runtime.NativeCallContext;
import fr.vriege.rgn.internal.framework.abi.NativeAbi;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandle;

/** Typed stateless arrival-layout downcall; geometry stays native. */
public final class NativeArrivalLayoutCalls {
    private final NativeCallContext context;
    private final MethodHandle propose;
    private final MethodHandle prepare;
    private final MethodHandle rested;

    public NativeArrivalLayoutCalls(NativeCallContext context) {
        this.context = context;
        rested = bind(
                context.linker(),
                context.dispatch(),
                NativeAbi.Api.RESTED_ARRIVALS_PROPOSE,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, JAVA_LONG, JAVA_LONG, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        prepare = bind(
                context.linker(),
                context.dispatch(),
                NativeAbi.Api.ARRIVAL_PLACEMENT_PREPARE,
                ofInt(
                        ADDRESS,
                        JAVA_LONG,
                        JAVA_LONG,
                        JAVA_INT,
                        JAVA_LONG,
                        JAVA_LONG,
                        JAVA_FLOAT,
                        JAVA_LONG,
                        ADDRESS,
                        ADDRESS,
                        JAVA_LONG,
                        ADDRESS));
        propose = bind(
                context.linker(),
                context.dispatch(),
                NativeAbi.Api.ARRIVAL_LAYOUT_PROPOSE,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, JAVA_LONG, JAVA_INT, JAVA_LONG, JAVA_LONG, JAVA_FLOAT, ADDRESS));
    }

    public void propose(
            MemorySegment participants,
            long count,
            long stride,
            long self,
            int algorithm,
            long option,
            long maximumOptions,
            float margin,
            MemorySegment output) {
        context.check(
                intCall(propose, participants, count, stride, self, algorithm, option, maximumOptions, margin, output));
    }

    public void prepare(
            MemorySegment participants,
            long count,
            long stride,
            int algorithm,
            long option,
            long maximumOptions,
            float margin,
            long maximumBytes,
            MemorySegment execution,
            MemorySegment output,
            long capacity,
            MemorySegment info) {
        context.check(intCall(
                prepare,
                participants,
                count,
                stride,
                algorithm,
                option,
                maximumOptions,
                margin,
                maximumBytes,
                execution,
                output,
                capacity,
                info));
    }

    public void rested(
            MemorySegment participants,
            long count,
            long stride,
            long maximumParticipants,
            long maximumBytes,
            MemorySegment execution,
            MemorySegment output,
            long capacity,
            MemorySegment info) {
        context.check(intCall(
                rested,
                participants,
                count,
                stride,
                maximumParticipants,
                maximumBytes,
                execution,
                output,
                capacity,
                info));
    }
}
