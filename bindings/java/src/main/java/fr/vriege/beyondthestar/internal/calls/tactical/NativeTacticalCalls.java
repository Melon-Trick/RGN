package fr.vriege.beyondthestar.internal.calls.tactical;

import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.bind;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.intCall;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofInt;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofVoid;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.voidCall;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.runtime.NativeCallContext;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import java.lang.foreign.Arena;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandle;

/** Typed tactical ABI adapter; execution remains native. */
public final class NativeTacticalCalls {
    private final NativeCallContext context;
    private final MethodHandle tacticalCreate;
    private final MethodHandle tacticalDestroy;
    private final MethodHandle tacticalInfo;
    private final MethodHandle tacticalMessage;
    private final MethodHandle tacticalRegion;
    private final MethodHandle tacticalRegionIndices;
    private final MethodHandle tacticalFindBest;

    public NativeTacticalCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        tacticalCreate = bind(linker, dispatch, NativeAbi.Api.TACTICAL_CREATE, ofInt(ADDRESS, ADDRESS, ADDRESS));
        tacticalDestroy = bind(linker, dispatch, NativeAbi.Api.TACTICAL_DESTROY, ofVoid(ADDRESS));
        tacticalInfo = bind(linker, dispatch, NativeAbi.Api.TACTICAL_INFO, ofInt(ADDRESS, ADDRESS));
        tacticalMessage =
                bind(linker, dispatch, NativeAbi.Api.TACTICAL_MESSAGE, ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        tacticalRegion = bind(linker, dispatch, NativeAbi.Api.TACTICAL_REGION, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        tacticalRegionIndices = bind(
                linker,
                dispatch,
                NativeAbi.Api.TACTICAL_REGION_INDICES,
                ofInt(ADDRESS, JAVA_LONG, JAVA_INT, JAVA_LONG, JAVA_LONG, ADDRESS));
        tacticalFindBest = bind(
                linker,
                dispatch,
                NativeAbi.Api.TACTICAL_FIND_BEST,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
    }

    public MemorySegment tacticalCreate(MemorySegment source, MemorySegment settings, Arena arena) {
        return this.context.outputHandle(tacticalCreate, "tactical_create", arena, source, settings);
    }

    public void tacticalDestroy(MemorySegment result) {
        voidCall(tacticalDestroy, result);
    }

    public void tacticalInfo(MemorySegment result, MemorySegment output) {
        this.context.check(intCall(tacticalInfo, result, output));
    }

    public void tacticalMessage(MemorySegment result, MemorySegment output, long capacity, MemorySegment count) {
        this.context.check(intCall(tacticalMessage, result, output, capacity, count));
    }

    public void tacticalRegion(MemorySegment result, long index, MemorySegment output) {
        this.context.check(intCall(tacticalRegion, result, index, output));
    }

    public void tacticalRegionIndices(
            MemorySegment result, long index, int visible, long first, long count, MemorySegment output) {
        this.context.check(intCall(tacticalRegionIndices, result, index, visible, first, count, output));
    }

    public void tacticalFindBest(
            MemorySegment result, MemorySegment query, MemorySegment output, long capacity, MemorySegment count) {
        this.context.check(intCall(tacticalFindBest, result, query, output, capacity, count));
    }
}
