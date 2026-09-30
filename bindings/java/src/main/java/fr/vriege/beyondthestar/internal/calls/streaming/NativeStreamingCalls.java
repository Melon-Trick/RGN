package fr.vriege.beyondthestar.internal.calls.streaming;

import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.bind;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.intCall;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofInt;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofVoid;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.voidCall;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.runtime.NativeCallContext;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeCallbackOwner;
import java.lang.foreign.Arena;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandle;

/** Typed streaming ABI adapter; execution remains native. */
public final class NativeStreamingCalls {
    private final NativeCallContext context;
    private final MethodHandle streamingResidency;
    private final MethodHandle streamingResidencyHint;
    private final MethodHandle streamingInvokerVelocity;
    private final MethodHandle streamingCreate;
    private final MethodHandle streamingDestroy;
    private final MethodHandle streamingRegisterChunk;
    private final MethodHandle streamingUnregisterChunk;
    private final MethodHandle streamingAddInvoker;
    private final MethodHandle streamingUpdateInvoker;
    private final MethodHandle streamingRemoveInvoker;
    private final MethodHandle streamingUpdate;
    private final MethodHandle streamingClear;
    private final MethodHandle streamingGetStats;
    private final MethodHandle streamingLoadedChunks;
    private final MethodHandle streamingCaptureSnapshot;
    private final MethodHandle streamingRoute;

    public NativeStreamingCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        streamingResidency = bind(linker, dispatch, NativeAbi.Api.STREAMING_RESIDENCY, ofInt(ADDRESS, ADDRESS));
        streamingResidencyHint =
                bind(linker, dispatch, NativeAbi.Api.STREAMING_RESIDENCY_HINT, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        streamingInvokerVelocity =
                bind(linker, dispatch, NativeAbi.Api.STREAMING_INVOKER_VELOCITY, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        streamingCreate = bind(linker, dispatch, NativeAbi.Api.STREAMING_CREATE, ofInt(ADDRESS, ADDRESS));
        streamingDestroy = bind(linker, dispatch, NativeAbi.Api.STREAMING_DESTROY, ofVoid(ADDRESS));
        streamingRegisterChunk =
                bind(linker, dispatch, NativeAbi.Api.STREAMING_REGISTER_CHUNK, ofInt(ADDRESS, ADDRESS));
        streamingUnregisterChunk =
                bind(linker, dispatch, NativeAbi.Api.STREAMING_UNREGISTER_CHUNK, ofInt(ADDRESS, JAVA_LONG));
        streamingAddInvoker =
                bind(linker, dispatch, NativeAbi.Api.STREAMING_ADD_INVOKER, ofInt(ADDRESS, ADDRESS, ADDRESS));
        streamingUpdateInvoker =
                bind(linker, dispatch, NativeAbi.Api.STREAMING_UPDATE_INVOKER, ofInt(ADDRESS, ADDRESS));
        streamingRemoveInvoker =
                bind(linker, dispatch, NativeAbi.Api.STREAMING_REMOVE_INVOKER, ofInt(ADDRESS, JAVA_LONG));
        streamingUpdate = bind(linker, dispatch, NativeAbi.Api.STREAMING_UPDATE, ofInt(ADDRESS));
        streamingClear = bind(linker, dispatch, NativeAbi.Api.STREAMING_CLEAR, ofInt(ADDRESS));
        streamingGetStats = bind(linker, dispatch, NativeAbi.Api.STREAMING_GET_STATS, ofInt(ADDRESS, ADDRESS));
        streamingLoadedChunks = bind(
                linker, dispatch, NativeAbi.Api.STREAMING_LOADED_CHUNKS, ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        streamingCaptureSnapshot =
                bind(linker, dispatch, NativeAbi.Api.STREAMING_CAPTURE_SNAPSHOT, ofInt(ADDRESS, ADDRESS));
        streamingRoute =
                bind(linker, dispatch, NativeAbi.Api.STREAMING_ROUTE, ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS));
    }

    public void streamingResidency(MemorySegment owner, MemorySegment data) {
        this.context.check(intCall(streamingResidency, owner, data));
    }

    public void streamingResidencyHint(MemorySegment owner, long id, MemorySegment data) {
        this.context.check(intCall(streamingResidencyHint, owner, id, data));
    }

    public void streamingInvokerVelocity(MemorySegment owner, long id, MemorySegment data) {
        this.context.check(intCall(streamingInvokerVelocity, owner, id, data));
    }

    public MemorySegment streamingRoute(MemorySegment a0, MemorySegment a1, MemorySegment a2, Arena arena) {
        return this.context.outputHandle(streamingRoute, "coarse topology", arena, a0, a1, a2);
    }

    public MemorySegment streamingCreate(MemorySegment settings, Arena arena) {
        return this.context.outputHandle(streamingCreate, "streaming", arena, settings);
    }

    public void streamingDestroy(MemorySegment stream) {
        voidCall(streamingDestroy, stream);
    }

    public void streamingRegisterChunk(MemorySegment stream, MemorySegment settings) {
        this.context.check(intCall(streamingRegisterChunk, stream, settings));
    }

    public void streamingUnregisterChunk(MemorySegment stream, long id) {
        this.context.check(intCall(streamingUnregisterChunk, stream, id));
    }

    public long streamingAddInvoker(MemorySegment stream, MemorySegment invoker, Arena arena) {
        return this.context.invokerId(streamingAddInvoker, stream, invoker, arena);
    }

    public void streamingUpdateInvoker(MemorySegment stream, MemorySegment invoker) {
        this.context.check(intCall(streamingUpdateInvoker, stream, invoker));
    }

    public void streamingRemoveInvoker(MemorySegment stream, long id) {
        this.context.check(intCall(streamingRemoveInvoker, stream, id));
    }

    public void streamingUpdate(MemorySegment stream) {
        NativeCallbackOwner.invokeChecked(() -> {
            this.context.check(intCall(streamingUpdate, stream));
            return null;
        });
    }

    public void streamingClear(MemorySegment stream) {
        this.context.check(intCall(streamingClear, stream));
    }

    public void streamingGetStats(MemorySegment stream, MemorySegment output) {
        this.context.check(intCall(streamingGetStats, stream, output));
    }

    public void streamingLoadedChunks(MemorySegment stream, MemorySegment output, long capacity, MemorySegment count) {
        this.context.check(intCall(streamingLoadedChunks, stream, output, capacity, count));
    }

    public MemorySegment streamingCaptureSnapshot(MemorySegment stream, Arena arena) {
        return this.context.outputHandle(streamingCaptureSnapshot, "streaming snapshot", arena, stream);
    }
}
